# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# run_capture_known_color_win32_selftest.py - the controls of run_capture_known_color_win32.py, loaded
# only by that driver's
# own --selftest (CAPTURE-DRIVER-SPLIT, D-W8-178, D-W8-185: a driver's controls live beside it). A pure move: the same
# names, the same count. Standard library only (GL-07).

from pathlib import Path
import ast
import builtins
import os
import subprocess
import sys
from run_capture_known_color_win32 import *  # the driver's names, unqualified, as before the move
from selftest_controls import CHECKS, check
import win32_capture_process
from win32_capture_protocol import directory_links

DRIVER_SCRIPT = Path(__file__).resolve().parent / "run_capture_known_color_win32.py"


# -- selftest ---------------------------------------------------------





def selftest_classification():
    check("off com saida 0 roda", classify_tool_run("off", 0, "...") == "ran")
    check("off com saida 1 falha", classify_tool_run("off", 1, "...") == "failed")
    absent_text = f"... {ABSENCE_LINE} ...\nfixture exit=77\n"
    check("on com a linha de ausencia e a saida 77 da fixture e ausencia declarada",
          classify_tool_run("on", TOOL_FIXTURE_FAILED, absent_text) == "absent")
    check("off com a linha de ausencia NAO e ausencia: so o on declara",
          classify_tool_run("off", TOOL_FIXTURE_FAILED, absent_text) == "failed")
    check("on com saida 1 mas SEM a linha de ausencia falha",
          classify_tool_run("on", TOOL_FIXTURE_FAILED, "fixture exit=1\n") == "failed")
    check("on com a linha de ausencia mas fixture que saiu com outro codigo falha",
          classify_tool_run("on", TOOL_FIXTURE_FAILED, f"{ABSENCE_LINE}\nfixture exit=3\n") == "failed")
    check("on com saida 2 da ferramenta falha mesmo com a linha", classify_tool_run("on", 2, absent_text) == "failed")
    check("on que roda de verdade (saida 0) roda", classify_tool_run("on", 0, "ok") == "ran")


def make_config(root):
    return run_config(tool="TOOL", fixture="FIXTURE", out_dir=Path(root) / "out", probes_dir=Path(root) / "probes")


def selftest_clean_output():
    with tempfile.TemporaryDirectory() as tmp:
        config = make_config(tmp)
        (config.out_dir / "off" / "capture").mkdir(parents=True)
        (config.out_dir / "off" / "capture" / "stale.raw").write_bytes(b"x")
        (config.out_dir / "on").mkdir()
        clean_mode_output(config, "off")
        check("saida velha do modo e apagada, a do outro modo fica",
              not (config.out_dir / "off").exists() and (config.out_dir / "on").exists())
        for bad in ("", "..", "../x", "dev"):
            try:
                clean_mode_output(config, bad)
            except ValueError:
                continue
            check(f"modo {bad!r} fora do conjunto e recusado antes de apagar", False)
        check("modo recusado nao apagou nada", (config.out_dir / "on").exists())


def selftest_exact_modes():
    check("conjunto exato {off, on} passa em qualquer ordem",
          modes_are_exact(["off", "on"]) and modes_are_exact(["on", "off"]))
    check("conjunto errado reprova (off off, so off, on on, tres)",
          not modes_are_exact(["off", "off"]) and not modes_are_exact(["off"])
          and not modes_are_exact(["on", "on"]) and not modes_are_exact(["off", "on", "on"])
          and not modes_are_exact([]))


def selftest_measured_lines():
    absent = [mode_result("off", "ran", alpha_compared=0), mode_result("on", "absent")]
    check("linhas MEASURED: alfa comparado 0 e sRGB ligado ausente 1",
          measured_lines(absent) == ["MEASURED capture_known_color_smoke.capture_alpha_compared=0",
                                     "MEASURED capture_known_color_smoke.srgb_on_absent=1"])
    ran = [mode_result("off", "ran", alpha_compared=76800), mode_result("on", "ran", alpha_compared=76800)]
    check("linhas MEASURED: se o on rodou, srgb_on_absent=0 e o alfa e a soma",
          measured_lines(ran) == ["MEASURED capture_known_color_smoke.capture_alpha_compared=153600",
                                  "MEASURED capture_known_color_smoke.srgb_on_absent=0"])


def selftest_title_matches_the_fixture():
    check("o fonte da fixture existe (piso, GL-40): um so, em tests/parity, para os dois sistemas",
          FIXTURE_SOURCE.is_file())
    text = FIXTURE_SOURCE.read_text(encoding="utf-8", errors="replace")
    check("o titulo que o driver passa e o que a fixture da a janela", f'"{WINDOW_TITLE}"' in text)
    check("a linha de ausencia que o driver procura e a que a fixture imprime, e a saida dela e 77",
          f'"{ABSENCE_LINE}' in text and "k_exit_declared_absence = 77" in text)
    check("a gramatica que o driver usa e a que a fixture aceita: --hold-until-close <ms>",
          '"--hold-until-close"' in text and "--hold-until-close" in " ".join(
              str(part) for part in tool_command(make_config("."), "off")))
    check("as sabotagens que o driver entrega a fixture sao exatamente as que a fixture conhece, e occlude nao",
          all(f'"{name}"' in text for name in FIXTURE_SABOTAGES) and '"occlude"' not in text)


def selftest_tool_command():
    with tempfile.TemporaryDirectory() as tmp:
        config = make_config(tmp)
        command = tool_command(config, "off")
        check("comando da ferramenta: titulo, saida e os dois orcamentos dela antes de --, "
              "a linha da fixture depois, com o orcamento de espera",
              command[0] == "TOOL" and command[command.index("--title") + 1] == WINDOW_TITLE
              and command[command.index("--out") + 1] == config.out_dir / "off" / "capture"
              and command[command.index("--present-budget-ms") + 1] == str(PRESENT_BUDGET_MS)
              and command[command.index("--exit-budget-ms") + 1] == str(EXIT_BUDGET_MS)
              and command.index("--exit-budget-ms") < command.index("--")
              and command[command.index("--") + 1:] == ["FIXTURE", "off", config.out_dir / "off" / "readback",
                                                        "--hold-until-close", str(HOLD_UNTIL_CLOSE_MS)])
        config.sabotage = "swap_red_blue"
        check("sabotagem da fixture vai por ultimo, para a fixture, depois do orcamento de espera",
              tool_command(config, "on")[-1] == "swap_red_blue"
              and tool_command(config, "on")[-3] == "--hold-until-close")


def selftest_tool_receives_the_driver_budgets():
    """D-W8-61: the driver OWNS the present and exit budgets and hands them to the tool, before `--`
    (they are the tool's options, never the fixture's). The grammar is also read from the tool's source."""
    command = tool_command(make_config("."), "off")
    separator = command.index("--")
    check("o comando da ferramenta passa --present-budget-ms com o valor do driver, antes do --",
          "--present-budget-ms" in command[:separator]
          and command[command.index("--present-budget-ms") + 1] == str(PRESENT_BUDGET_MS))
    check("o comando da ferramenta passa --exit-budget-ms com o valor do driver, antes do --",
          "--exit-budget-ms" in command[:separator]
          and command[command.index("--exit-budget-ms") + 1] == str(EXIT_BUDGET_MS))
    check("os orcamentos da ferramenta NAO chegam a fixture (depois do --)",
          "--present-budget-ms" not in command[separator + 1:] and "--exit-budget-ms" not in command[separator + 1:])
    options_text = OPTIONS_SOURCE.read_text(encoding="utf-8", errors="replace")
    check("a gramatica que o driver usa e a que a ferramenta aceita: --present-budget-ms e --exit-budget-ms",
          '"--present-budget-ms"' in options_text and '"--exit-budget-ms"' in options_text)


def selftest_budgets_are_coherent():
    """D-W8-61: the RELATION between the budgets, not a number. Every mutant is the real set with ONE
    field changed, so a mutated constant of the file (H2 hold 1 ms, H3 hold 200000, H4 timeout 100,
    H5 floor 1) is caught by the control that holds the real values."""
    real = current_budgets()
    check("a relacao vale com as constantes reais do driver", budgets_are_coherent(real))
    check("H2: hold de 1 ms reprova (a janela nao cobre a fase de captura)",
          not budgets_are_coherent(replace(real, hold_ms=1)))
    check("H3: hold de 200000 ms reprova (a fixture orfa sobreviveria ao prazo do processo)",
          not budgets_are_coherent(replace(real, hold_ms=200000)))
    check("H4: prazo do processo de 100 s reprova (a soma dos orcamentos nao cabe)",
          not budgets_are_coherent(replace(real, timeout_s=100)))
    check("H5: piso de 1 ms deixa o hold de 1 ms passar, e por isso o controle H2 o mata",
          budgets_are_coherent(replace(real, hold_ms=1, floor_ms=1))
          and not budgets_are_coherent(replace(real, hold_ms=1)))
    check("o orcamento de apresentacao, o de saida e a folga de morte entram na soma",
          not budgets_are_coherent(replace(real, present_ms=real.timeout_s * 1000))
          and not budgets_are_coherent(replace(real, exit_ms=real.timeout_s * 1000))
          and not budgets_are_coherent(replace(real, kill_grace_s=real.timeout_s)))
    check("I-2: apresentacao de 0, 1000 e 5000 ms reprova (abaixo do piso: teto medido de 1,21 s do teste "
          "inteiro, com margem)",
          not any(budgets_are_coherent(replace(real, present_ms=value)) for value in (0, 1000, 5000)))
    check("I-2: saida de 0, 1000 e 5000 ms reprova (abaixo do piso: teto medido de 1,21 s do teste "
          "inteiro, com margem)",
          not any(budgets_are_coherent(replace(real, exit_ms=value)) for value in (0, 1000, 5000)))
    check("I-2: folga de morte de 0 s reprova (sem tempo para o pipe fechar depois do kill)",
          not budgets_are_coherent(replace(real, kill_grace_s=0)))
    check("I-2: o piso de 1 deixa os valores baixos passarem, e por isso os controles acima os matam",
          budgets_are_coherent(replace(real, present_ms=0, present_floor_ms=0))
          and budgets_are_coherent(replace(real, exit_ms=0, exit_floor_ms=0))
          and budgets_are_coherent(replace(real, kill_grace_s=0, grace_floor_s=0)))
    check("I-2: cada piso e' inclusivo (o valor igual ao piso passa, um a menos reprova)",
          budgets_are_coherent(replace(real, present_ms=real.present_floor_ms))
          and not budgets_are_coherent(replace(real, present_ms=real.present_floor_ms - 1))
          and budgets_are_coherent(replace(real, exit_ms=real.exit_floor_ms))
          and not budgets_are_coherent(replace(real, exit_ms=real.exit_floor_ms - 1))
          and budgets_are_coherent(replace(real, kill_grace_s=real.grace_floor_s))
          and not budgets_are_coherent(replace(real, kill_grace_s=real.grace_floor_s - 1)))
    # The timeout is in whole seconds, so the exact fit is the sum rounded UP to a second: it holds
    # whatever the millisecond budgets are, even one that is not a multiple of 1000 (C-5 of the review).
    total_ms = real.present_ms + real.hold_ms + real.exit_ms + real.kill_grace_s * 1000
    fits_s = -(-total_ms // 1000)
    check("a soma que fecha no prazo (arredondada para cima ao segundo) passa, um segundo a menos reprova",
          budgets_are_coherent(replace(real, timeout_s=fits_s))
          and not budgets_are_coherent(replace(real, timeout_s=fits_s - 1)))
    check("o arredondamento vale para um orcamento que nao e' multiplo de 1000 (30500 ms)",
          budgets_are_coherent(replace(real, present_ms=30500, timeout_s=-(-(total_ms + 500) // 1000)))
          and not budgets_are_coherent(replace(real, present_ms=30500, timeout_s=-(-(total_ms + 500) // 1000) - 1)))


def selftest_occlude_reaches_only_the_tool():
    with tempfile.TemporaryDirectory() as tmp:
        config = make_config(tmp)
        config.sabotage = "occlude"
        command = tool_command(config, "off")
        separator = command.index("--")
        check("occlude chega a ferramenta como --sabotage-occlude, antes do --",
              "--sabotage-occlude" in command[:separator])
        check("occlude NAO chega a fixture (depois do --)",
              "occlude" not in command[separator + 1:] and "--sabotage-occlude" not in command[separator + 1:])
        for other in FIXTURE_SABOTAGES + ("",):
            config.sabotage = other
            check(f"a sabotagem {other!r} nao liga o oclusor da ferramenta",
                  "--sabotage-occlude" not in tool_command(config, "off"))
        check("argumentos: occlude e as tres da fixture sao aceitos, um nome desconhecido e recusado",
              all(parse_args(["--sabotage", name, "T", "F", "o"]) is not None
                  for name in ("occlude",) + FIXTURE_SABOTAGES)
              and parse_args(["--sabotage", "occlude_typo", "T", "F", "o"]) is None
              and parse_args(["T", "F", "o"]) is not None)


def selftest_count_pairs():
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        check("diretorio inexistente conta zero pares", count_pairs(root / "nope") == 0)
        (root / "conn1_surface1.raw").write_bytes(b"x")
        check("raw sem meta conta -1", count_pairs(root) == -1)
        (root / "conn1_surface1.meta").write_text("m")
        check("um par conta 1", count_pairs(root) == 1)
        (root / "conn2_surface1.raw").write_bytes(b"x")
        (root / "conn2_surface1.meta").write_text("m")
        check("dois pares contam 2", count_pairs(root) == 2)


DECLARED_SKIPS = []  # GATE-SYMLINK-ENUMERATION: refused links, named; reported apart from the OK count
LINK_OK = []  # the link controls that passed; they are NOT in the "N controles OK" line (that count is invariant)
LINK_CONTROLS = ("SYMLINK-DIR", "SYMLINK-ARQUIVO", "VINCULO-QUEBRADO")
MOTIVO_TODOS_PULADOS = "todos os controles de vinculo pularam num posix"


def link_check(name, condition):
    """A check of a link control: a pass goes to LINK_OK, never to CHECKS, so a refused link cannot move the
    invariant count. A false condition still stops the selftest, like check()."""
    if not condition:
        print(f"selftest: {name} FALHOU", file=sys.stderr)
        sys.exit(1)
    LINK_OK.append(name)


def _declared_link(target, link, is_dir, rotulo, record=True):
    """GATE-SYMLINK-ENUMERATION: True when the link was made. A refused link is a DECLARED skip: it is printed and
    named (and listed in DECLARED_SKIPS when record), it returns None, never True, and it writes no OK check."""
    try:
        os.symlink(target, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        if record and not _pulo_vale():
            print(f"selftest: VINCULO-SUBSTITUIDO-NAO-ACEITO FALHOU ({SUBSTITUIDO_MOTIVO}; {rotulo})", file=sys.stderr)
            sys.exit(1)
        print(f"selftest: {rotulo} PULADO (o SO recusou o vinculo simbolico: {exc}; declarado, fora dos OK)")
        if record:
            DECLARED_SKIPS.append(rotulo)
        return None
    return True


def selftest_count_pairs_skips_directory_link():
    # GATE-SYMLINK-ENUMERATION: a link to a DIRECTORY named *.raw is not a capture. Before the fix it made
    # count_pairs answer -1 with the message of a .raw without .meta; now it is skipped, counted and declared.
    # Only when both link controls skip on posix does it reprove: then nothing was proven.
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        for mechanism in MECHANISMS:
            mechanism_dir = root / mechanism
            mechanism_dir.mkdir()
            (mechanism_dir / "conn1_surface1.raw").write_bytes(b"x")
            (mechanism_dir / "conn1_surface1.meta").write_text("m")
        target = root / "alvo_dir"
        target.mkdir()
        if _declared_link(target, root / MECHANISMS[0] / "zz-dlink.raw", True, "SYMLINK-DIR") is not None:
            link_check("SYMLINK-DIR: vinculo para diretorio em *.raw nao reprova o par (conta 1)",
                  count_pairs(root / MECHANISMS[0]) == 1)
            link_check("SYMLINK-DIR: vinculo para diretorio em *.raw e' contado (1)",
                  directory_links(root / MECHANISMS[0]) == 1)
            stdout = io.StringIO()
            with contextlib.redirect_stdout(stdout):
                code = check_capture_pairs(root, "quem_chama_teste")
            declared = "quem_chama_teste: 1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"
            link_check("SYMLINK-DIR: check_capture_pairs declara o vinculo e aceita os dois pares",
                  code == 0 and any(line.startswith(declared) for line in stdout.getvalue().splitlines()))
    # SYMLINK-ARQUIVO: a *.raw link to a FILE is still a capture; skipping every link would miss this pair.
    with tempfile.TemporaryDirectory() as tmp:
        file_root = Path(tmp) / "flink"
        file_root.mkdir()
        (file_root / "real.raw").write_bytes(b"x")
        (file_root / "real.meta").write_text("m")
        (file_root / "zz-flink.meta").write_text("m")
        if _declared_link(file_root / "real.raw", file_root / "zz-flink.raw", False, "SYMLINK-ARQUIVO") is not None:
            link_check("SYMLINK-ARQUIVO: vinculo para arquivo em *.raw continua capturado (conta 2)",
                  count_pairs(file_root) == 2)


# PINNED children run the driver's own --selftest in a CHILD process (python -I, named time limit) with os.symlink
# refused. A child is recognised ONLY when it is isolated (sys.flags.isolated, which only `python -I` sets) AND carries
# the builtins marker, which must name its parent (== os.getppid()). The parent never treats itself as a child, and
# without isolated the marker is ignored: an environment that forges the marker (PYTHONPATH + sitecustomize) is not a
# child, and the forger control below rejects it. This is a boundary against inherited environment; code the invoker
# runs in this same process is outside it (declared).
_CHILD_BOOT = (
    "import builtins, os, runpy, sys\n"
    "builtins._GLINTFX_FILHO_PAI = {pai}\n"
    "sys.path.insert(0, os.path.dirname(sys.argv[1]))\n"
    "_real = os.symlink\n"
    "def _recusa(src, dst, target_is_directory=False, **kw):\n"
    "    if {modo}:\n"
    "        raise OSError(1, 'simulado: SO recusa vinculo simbolico')\n"
    "    return _real(src, dst, target_is_directory=target_is_directory, **kw)\n"
    "os.symlink = _recusa\n"
    "sys.argv = [sys.argv[1], '--selftest']\n"
    "runpy.run_path(sys.argv[0], run_name='__main__')\n"
)
_TEMPO_FILHO_S = 120  # named time limit for each child
# A forging invoker's sitecustomize on PYTHONPATH replaces os.symlink with a PYTHON function. TOTAL refuses every
# link; PARCIAL refuses only links to directories. Either way the replacement is not the native function.
_FORJADOR_SITECUSTOMIZE = (
    "import os\n"
    "def _recusa(*_a, **_k):\n"
    "    raise OSError(1, 'simulado: SO recusa vinculo simbolico')\n"
    "os.symlink = _recusa\n"
)
_FORJADOR_PARCIAL_SITECUSTOMIZE = (
    "import os\n"
    "_real = os.symlink\n"
    "def _recusa(src, dst, target_is_directory=False, **kw):\n"
    "    if target_is_directory:\n"
    "        raise OSError(1, 'simulado: SO recusa vinculo simbolico para diretorio')\n"
    "    return _real(src, dst, target_is_directory=target_is_directory, **kw)\n"
    "os.symlink = _recusa\n"
)
SUBSTITUIDO_NOME = "VINCULO-SUBSTITUIDO-NAO-ACEITO"
SUBSTITUIDO_MOTIVO = "os.symlink substituído: pulo não aceito"


def _classifica_filho(isolado, marca, pid_pai):
    """None: not a pinned child (not isolated, or no marker). True: isolated, marker names our parent. False: isolated,
    marker names another parent. Pure, so PREDICADOS-DO-FILHO pins each branch."""
    if not isolado or marca is None:
        return None
    return marca == pid_pai


def _roda_forjador(isolado, argv):
    """The forger control runs only in the top-level process. Its own forged run is marked by an ARGUMENT
    (--sem-forjador), never by an environment variable, because a forger controls the environment."""
    return not isolado and "--sem-forjador" not in argv


def _symlink_nativo():
    f = os.symlink
    return type(f).__name__ == "builtin_function_or_method" and getattr(f, "__module__", None) in ("posix", "nt")


def _pulo_vale():
    """A declared link skip counts on posix only if os.symlink is the native function, or this process is a verified
    pinned child (its boot replaces os.symlink on purpose, and the marker names its parent)."""
    if os.name != "posix" or _symlink_nativo():
        return True
    return _classifica_filho(sys.flags.isolated, getattr(builtins, "_GLINTFX_FILHO_PAI", None), os.getppid()) is True


def _filho_isolado(nome):
    """False: not a pinned child, the control runs itself. True: a pinned child whose marker names our parent (the
    control stops here). A marker naming another parent FAILS by name."""
    veredito = _classifica_filho(sys.flags.isolated, getattr(builtins, "_GLINTFX_FILHO_PAI", None), os.getppid())
    if veredito is None:
        return False
    check(f"{nome}: filho isolado lancado pelo pai certo (guarda)", veredito)
    return True


def _check_child(name, ok, output):
    """check() over a child process: on failure the child's own output is printed first, so the red names its cause."""
    if not ok:
        print(f"selftest: saida do filho de {name}:\n{output}", file=sys.stderr)
    check(name, ok)


def _roda_filho(modo, nome):
    """The driver's --selftest in a child, os.symlink refused where `modo` is true. A timeout FAILS by name."""
    if _classifica_filho(sys.flags.isolated, getattr(builtins, "_GLINTFX_FILHO_PAI", None), os.getppid()) is not None:
        check(f"{nome}: filho tentou lancar outro filho (reentrada cortada)", False)
    try:
        return subprocess.run([sys.executable, "-I", "-c", _CHILD_BOOT.format(pai=os.getpid(), modo=modo),
                               str(DRIVER_SCRIPT)], capture_output=True, text=True, timeout=_TEMPO_FILHO_S,
                              check=False)
    except subprocess.TimeoutExpired:
        check(f"{nome}: o filho passou do tempo-limite de {_TEMPO_FILHO_S} s", False)
        return None


def selftest_vinculo_recusado_pinned_by_name():
    # VINCULO-RECUSADO-NUM-POSIX: the rule "every link control skipped on posix reproves" is pinned BY NAME. With
    # every link refused, the child reproves with the reason named on posix; elsewhere (no privilege is not a
    # reproof) it passes.
    nome = "VINCULO-RECUSADO-NUM-POSIX"
    if _filho_isolado(nome):
        return
    proc = _roda_filho("True", nome)
    texto = proc.stdout + proc.stderr
    if os.name == "posix":
        ok = proc.returncode == 1 and MOTIVO_TODOS_PULADOS in texto
    else:
        ok = proc.returncode == 0 and MOTIVO_TODOS_PULADOS not in texto
    _check_child(f"{nome}: recusa total reprova num posix com o motivo nomeado; fora de posix passa", ok, texto)


def selftest_pulado_fora_da_contagem():
    # VINCULO-PULADO-FORA-DA-CONTAGEM: under an injected PARTIAL refusal (directory links only) the invariant line
    # stays "115 controles OK" and the skip is reported on the vinculos line, never counted as OK. A skip that
    # counts as True (the sentinel mutant) moves the invariant line, and this control names it.
    nome = "VINCULO-PULADO-FORA-DA-CONTAGEM"
    if _filho_isolado(nome):
        return
    proc = _roda_filho("target_is_directory", nome)
    if proc is None:
        return
    linhas = (proc.stdout + proc.stderr).splitlines()
    esperadas = ["selftest: 129 controles OK",
                 "selftest: vinculos: 2 ok, 1 PULADO(s) declarado(s), fora dos controles OK (SYMLINK-DIR)"]
    _check_child(f"{nome}: recusa parcial mantem a linha invariante e declara o pulo fora dos OK",
                 proc.returncode == 0 and all(linha in linhas for linha in esperadas), proc.stdout + proc.stderr)


def _forjador_controle(nome, sitecustomize):
    # The selftest runs as a NON-isolated process under a forging sitecustomize (argument --sem-forjador, so the
    # forger control does not recurse). The replacement of os.symlink is not native: the run must be rejected by
    # name. Elsewhere (non-posix) nothing is refused and rc is 0.
    if not _roda_forjador(sys.flags.isolated, sys.argv):
        check(f"{nome}: filho ou forjador nao relanca o controle forjador (guarda; conta igual no pai e no filho)", True)
        return
    with tempfile.TemporaryDirectory() as tmp:
        forjador = Path(tmp)
        (forjador / "sitecustomize.py").write_text(sitecustomize, encoding="utf-8")
        ambiente = dict(os.environ)
        ambiente["PYTHONPATH"] = os.pathsep.join(p for p in (str(forjador), ambiente.get("PYTHONPATH", "")) if p)
        try:
            proc = subprocess.run([sys.executable, str(DRIVER_SCRIPT), "--selftest", "--sem-forjador"],
                                  capture_output=True, text=True, timeout=_TEMPO_FILHO_S, check=False, env=ambiente)
        except subprocess.TimeoutExpired:
            check(f"{nome}: o forjador passou do tempo-limite de {_TEMPO_FILHO_S} s", False)
            return
    texto = proc.stdout + proc.stderr
    if os.name == "posix":
        ok = proc.returncode == 1 and SUBSTITUIDO_MOTIVO in texto
    else:
        ok = proc.returncode == 0 and "FALHOU" not in texto
    _check_child(f"{nome}: os.symlink substituido por ambiente nao passa (rejeitado nomeado no posix)", ok, texto)


def selftest_vinculo_forjado_nao_passa():
    _forjador_controle("VINCULO-FORJADO-NAO-PASSA", _FORJADOR_SITECUSTOMIZE)


def selftest_vinculo_forjado_parcial_nao_passa():
    _forjador_controle("VINCULO-FORJADO-PARCIAL-NAO-PASSA", _FORJADOR_PARCIAL_SITECUSTOMIZE)


def selftest_predicados_do_filho():
    # PREDICADOS-DO-FILHO: pins every branch of the guards, by name. U-isolated (the isolated test dropped) lets a
    # plain process with a forged marker count as a child; U-pid (the pid test dropped) accepts a child of another
    # parent; U-forjado-true (the forger flag read from the environment) disables the forger control.
    nome = "PREDICADOS-DO-FILHO"
    check(f"{nome}: processo nao isolado ignora a marca (U-isolated)", _classifica_filho(False, 99, 5) is None)
    check(f"{nome}: isolado sem marca nao e filho", _classifica_filho(True, None, 5) is None)
    check(f"{nome}: isolado com a marca do proprio pai e filho", _classifica_filho(True, 5, 5) is True)
    check(f"{nome}: isolado com marca de outro pai e reprovado (U-pid)", _classifica_filho(True, 6, 5) is False)
    builtins._GLINTFX_FORJADOR_FILHO = True
    try:
        check(f"{nome}: a bandeira de ambiente nao desliga o controle forjador (U-forjado-true)",
              _roda_forjador(False, ["run_capture_known_color_win32.py", "--selftest"]) is True)
    finally:
        del builtins._GLINTFX_FORJADOR_FILHO
    check(f"{nome}: o argumento --sem-forjador desliga o controle (no proprio forjador)",
          _roda_forjador(False, ["x", "--selftest", "--sem-forjador"]) is False)
    check(f"{nome}: filho isolado nunca roda o controle forjador", _roda_forjador(True, ["x"]) is False)


def selftest_declared_skip_is_not_counted_ok():
    # SYMLINK-RECUSADO: a refused link is a declared skip (None), never True, and it writes no OK check.
    real_symlink = os.symlink

    def refused(*_args, **_kwargs):
        raise OSError(1, "simulado: SO recusa vinculo simbolico")

    before = len(CHECKS)
    os.symlink = refused
    try:
        with tempfile.TemporaryDirectory() as tmp:
            made = _declared_link(Path(tmp) / "alvo", Path(tmp) / "link", True, "SYMLINK-RECUSADO (simulado)",
                                  record=False)
    finally:
        os.symlink = real_symlink
    check("SYMLINK-RECUSADO: recusa do SO devolve pulo (None) e nao conta como OK",
          made is None and len(CHECKS) == before)


def selftest_count_pairs_rejects_real_dir_and_broken_link():
    # GATE-SYMLINK-ENUMERATION: only a link to a DIRECTORY is skipped. A real directory named *.raw and a
    # broken *.raw link are not that: both still count, and reprove (-1), as before the fix.
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "conn1_surface1.raw").write_bytes(b"x")
        (root / "conn1_surface1.meta").write_text("m")
        (root / "x.raw").mkdir()
        check("DIR-REAL: diretorio real x.raw reprova a contagem (-1), nao some", count_pairs(root) == -1)
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "conn1_surface1.raw").write_bytes(b"x")
        (root / "conn1_surface1.meta").write_text("m")
        if _declared_link(root / "nao_existe", root / "x.raw", False, "VINCULO-QUEBRADO") is not None:
            link_check("VINCULO-QUEBRADO: vinculo quebrado em *.raw reprova a contagem (-1)", count_pairs(root) == -1)


def selftest_check_capture_pairs_names_the_caller():
    # An empty directory holds no pair, so the first mechanism is a FAIL. The check must say who
    # asked: every FAIL line starts with the caller's name, and at least one line exists (a check
    # that printed nothing would pass this comparison for free).
    with tempfile.TemporaryDirectory() as tmp:
        stderr = io.StringIO()
        with contextlib.redirect_stderr(stderr):
            code = check_capture_pairs(Path(tmp), "quem_chama_teste")
        lines = [line for line in stderr.getvalue().splitlines() if line]
        check("check_capture_pairs cita quem chamou em cada linha de FAIL",
              code == 1 and len(lines) >= 1
              and all(line.startswith("quem_chama_teste: FAIL") for line in lines))


class scripted_run:
    """A run() double: records every command, answers each helper by script name from `codes`, and
    plays the capture tool by calling `tool_effect(command)` (which writes what the tool would)."""

    def __init__(self, codes=None, tool_effect=None, tool_reply=(0, "tool ok\n"), outputs=None):
        self.codes = codes or {}
        self.tool_effect = tool_effect or (lambda command: None)
        self.tool_reply = tool_reply
        self.outputs = outputs or {}
        self.calls = []

    def __call__(self, command):
        self.calls.append([str(part) for part in command])
        if command[0] == "TOOL":
            self.tool_effect(command)
            return self.tool_reply
        key = Path(str(command[1])).name + (
            " " + str(command[2])
            if len(command) > 2 and str(command[2]).startswith("--") and "raw_to_png" in str(command[1])
            else ""
        )
        return self.codes.get(key, 0), self.outputs.get(key, "")

    def calls_of(self, script):
        return [call for call in self.calls if call[0] != "TOOL" and Path(call[1]).name == script]


def write_pairs(directory, count):
    directory.mkdir(parents=True, exist_ok=True)
    for index in range(count):
        (directory / f"conn1_surface{index + 1}.raw").write_bytes(b"x")
        (directory / f"conn1_surface{index + 1}.meta").write_text("m")


def tool_writing(pairs_by_mechanism):
    def effect(command):
        out = Path(command[command.index("--out") + 1])
        for mechanism, count in pairs_by_mechanism.items():
            write_pairs(out / mechanism, count)
    return effect


GOOD_COMPARE = "capture_vs_readback.py: pixels=76800 differing=0 alpha_not_compared=76800\n"


def silent():
    """The drivers print MEASURED lines; a selftest must never print them (the collector reads every
    test's log, and a selftest's value would collide with the real run's)."""
    return contextlib.redirect_stdout(io.StringIO())


def judge_with(codes, pairs, outputs=None):
    with tempfile.TemporaryDirectory() as tmp, silent():
        config = make_config(tmp)
        run = scripted_run(codes, tool_writing(pairs), outputs=outputs or {"capture_vs_readback.py": GOOD_COMPARE})
        return run_mode(config, "off", run), run, config


def selftest_wiring_all_clean():
    result, run, config = judge_with({}, {"printwindow": 1, "bitblt": 1})
    check("fiacao: tudo limpo passa o modo e o alfa comparado e pixels menos alpha_not_compared (0)",
          result.status == "ran" and result.passed() and result.alpha_compared == 0)
    compares = run.calls_of("capture_vs_readback.py")
    check("fiacao: o comparador roda UMA vez por mecanismo, sempre com a declaracao de alfa ausente",
          len(compares) == 2 and all(call[2] == "--alpha-absent-declared" for call in compares)
          and compares[0][3].endswith("printwindow") and compares[1][3].endswith("bitblt"))
    probes = run.calls_of("image_probe.py")
    check("fiacao: as sondas rodam sobre o PNG da LEITURA INTERNA com o arquivo de sondas do modo",
          len(probes) == 1 and probes[0][2].endswith("readback.png")
          and probes[0][3].endswith("capture_known_color_probes_off.txt"))
    readbacks = [call for call in run.calls_of("raw_to_png.py") if call[2] == "--readback"]
    check("fiacao: a leitura interna vira PNG pelo modo --readback, com o raw e o meta do modo",
          len(readbacks) == 1 and readbacks[0][3].endswith("readback_off.raw")
          and readbacks[0][4].endswith("readback_off.meta"))
    check("fiacao: cada captura vira PNG para o olho humano",
          len([call for call in run.calls_of("raw_to_png.py") if call[2] != "--readback"]) == 2)


def selftest_wiring_each_part_counts():
    both = {"printwindow": 1, "bitblt": 1}
    check("fiacao: ferramenta com saida 2 reprova o modo e nao chama nenhum auxiliar",
          not scripted_mode({}, both, tool_reply=(2, "x"))[0].passed()
          and scripted_mode({}, both, tool_reply=(2, "x"))[1].calls_of("capture_vs_readback.py") == [])
    for script in ("capture_vs_readback.py", "image_probe.py"):
        check(f"fiacao: {script} saindo 1 reprova o modo",
              not judge_with({script: 1}, both)[0].passed())
    check("fiacao: leitura interna que nao vira PNG reprova (e as sondas nao rodam)",
          not judge_with({"raw_to_png.py --readback": 1}, both)[0].passed()
          and judge_with({"raw_to_png.py --readback": 1}, both)[1].calls_of("image_probe.py") == [])
    check("fiacao: zero pares em um mecanismo reprova",
          not judge_with({}, {"printwindow": 1, "bitblt": 0})[0].passed())
    check("fiacao: dois pares em um mecanismo reprova (ambiguo)",
          not judge_with({}, {"printwindow": 2, "bitblt": 1})[0].passed())
    check("fiacao: comparador que sai 0 mas nao imprime o resumo reprova (saida nao entendida)",
          not judge_with({}, both, {"capture_vs_readback.py": "silencio"})[0].passed())


def scripted_mode(codes, pairs, tool_reply=(0, "tool ok\n")):
    with tempfile.TemporaryDirectory() as tmp, silent():
        config = make_config(tmp)
        run = scripted_run(codes, tool_writing(pairs), tool_reply, {"capture_vs_readback.py": GOOD_COMPARE})
        return run_mode(config, "off", run), run


# A coherent 2x2 frame, written by a tool double and judged by the REAL helpers. Top row
# (1,2,3,4)(5,6,7,8), bottom row (9,10,11,12)(13,14,15,16) as R,G,B,A; the readback holds the BOTTOM
# row first; the screen capture is XRGB8888 (B,G,R,X), top row first, tightly packed.
READBACK_RAW = bytes(range(9, 17)) + bytes(range(1, 9))
READBACK_META = "width=2\nheight=2\norigin=bottom_left\norder=rgba\n"
CAPTURE_META = "width=2\nheight=2\nstride=8\nformat=1\n"
CAPTURE_RAW = bytes([3, 2, 1, 0, 7, 6, 5, 0, 11, 10, 9, 0, 15, 14, 13, 0])
PROBES = "0 0 01020304\n1 1 0D0E0F10\n"


def fixture_arguments(command):
    """What follows `--` in the tool command: fixture, mode, readback directory, optional sabotage."""
    return command[command.index("--") + 1:]


def real_frame_tool(bitblt_raw=CAPTURE_RAW, readback_raw=READBACK_RAW):
    def effect(command):
        out = Path(command[command.index("--out") + 1])
        _, mode, readback = fixture_arguments(command)[:3]
        Path(readback).mkdir(parents=True, exist_ok=True)
        (Path(readback) / f"readback_{mode}.raw").write_bytes(readback_raw)
        (Path(readback) / f"readback_{mode}.meta").write_text(READBACK_META)
        for mechanism, raw in (("printwindow", CAPTURE_RAW), ("bitblt", bitblt_raw)):
            (out / mechanism).mkdir(parents=True, exist_ok=True)
            (out / mechanism / "conn1_surface1.raw").write_bytes(raw)
            (out / mechanism / "conn1_surface1.meta").write_text(CAPTURE_META)
    return effect


ABSENT_REPLY = (1, f"{ABSENCE_LINE}\nfixture exit=77\n")


class mode_aware_run:
    """off: the coherent tool double, real helpers. on: the fixture's declared absence."""

    def __init__(self, effect):
        self.effect = effect

    def __call__(self, command):
        if command[0] != "TOOL":
            return run_process(command)
        if fixture_arguments(command)[1] == "on":
            return ABSENT_REPLY
        self.effect(command)
        return 0, "tool ok\n"


def run_all_with_real_helpers(effect):
    with tempfile.TemporaryDirectory() as tmp, silent():
        config = make_config(tmp)
        config.probes_dir.mkdir()
        (config.probes_dir / "capture_known_color_probes_off.txt").write_text(PROBES)
        return run_all(config, mode_aware_run(effect))


def selftest_real_helpers_end_to_end():
    check("integracao: quadro coerente, ferramenta duble, auxiliares REAIS: passa (off roda, on ausente)",
          run_all_with_real_helpers(real_frame_tool()))
    altered = bytearray(CAPTURE_RAW)
    altered[2] ^= 0xFF  # the red byte of the top-left pixel of the BitBlt capture only
    check("integracao: um byte de RGB diferente na captura do BitBlt reprova",
          not run_all_with_real_helpers(real_frame_tool(bitblt_raw=bytes(altered))))
    drifted = bytearray(READBACK_RAW)
    drifted[7] ^= 0xFF  # the alpha of the bottom-right pixel (memory: bottom row first), probe (1,1)
    check("integracao: a leitura interna com alfa errado reprova nas sondas (o alfa da lib e provado AQUI)",
          not run_all_with_real_helpers(real_frame_tool(readback_raw=bytes(drifted))))


def selftest_process_level():
    with tempfile.TemporaryDirectory() as tmp:
        missing = [str(Path(tmp) / "no-such-tool.exe"), str(Path(tmp) / "no-such-fixture.exe"), str(Path(tmp) / "out")]
        proc = subprocess.run([sys.executable, str(DRIVER_SCRIPT), *missing],
                              capture_output=True, text=True, check=False)
        _check_child("processo: ferramenta inexistente sai 1 e imprime o resumo com os modos",
                     proc.returncode == 1 and "modos=off on reprovados=2" in proc.stdout, proc.stdout + proc.stderr)
    proc = subprocess.run([sys.executable, str(DRIVER_SCRIPT)], capture_output=True, text=True, check=False)
    _check_child("processo: sem argumentos sai 2", proc.returncode == 2, proc.stdout + proc.stderr)


def tool_writing_readback(mode="off"):
    def effect(command):
        _, _, readback = fixture_arguments(command)[:3]
        Path(readback).mkdir(parents=True, exist_ok=True)
        (Path(readback) / f"readback_{mode}.raw").write_bytes(READBACK_RAW)
        (Path(readback) / f"readback_{mode}.meta").write_text(READBACK_META)
    return effect


def selftest_tool_evidence_reaches_the_log():
    """The red of the plan is READ from the log: janelas=, visivel=, oclusao: and the absence line
    must reach the driver's own stdout, never stay in a variable."""
    evidence = ("win32_window_capture: janelas=1 visivel=0 iconico=0\n"
                "win32_window_capture: oclusao: OCLUIDA por classe=Progman\n")
    with tempfile.TemporaryDirectory() as tmp:
        captured = io.StringIO()
        with contextlib.redirect_stdout(captured):
            run_mode(make_config(tmp), "off", scripted_run(tool_reply=(2, evidence)))
        check("a saida da ferramenta (janelas=, visivel=, oclusao:) chega ao stdout do driver",
              "janelas=1 visivel=0 iconico=0" in captured.getvalue()
              and "OCLUIDA por classe=Progman" in captured.getvalue())
        captured = io.StringIO()
        with contextlib.redirect_stdout(captured):
            run_mode(make_config(tmp), "on", scripted_run(tool_reply=ABSENT_REPLY))
        check("a linha de ausencia declarada tambem chega ao stdout",
              ABSENCE_LINE in captured.getvalue())


def selftest_internal_reading_is_judged_even_when_the_tool_fails():
    """D-W8-36: the ruler must separate 'the internal reading is wrong' from 'the frame did not
    reach the system'. With the tool failing (exit 2: occluded window) the fixture has still written
    its readback BEFORE presenting, so the probes still run."""
    with tempfile.TemporaryDirectory() as tmp, silent():
        run = scripted_run(tool_effect=tool_writing_readback(), tool_reply=(2, "oclusao: OCLUIDA\n"))
        result = run_mode(make_config(tmp), "off", run)
        check("ferramenta saindo 2: o modo reprova, mas a leitura interna E julgada (sondas rodam)",
              not result.passed() and result.checks.get("tool") == 2 and result.checks.get("probes") == 0
              and len(run.calls_of("image_probe.py")) == 1 and run.calls_of("capture_vs_readback.py") == [])
    with tempfile.TemporaryDirectory() as tmp, silent():
        run = scripted_run(codes={"image_probe.py": 1}, tool_effect=tool_writing_readback(), tool_reply=(2, "x"))
        result = run_mode(make_config(tmp), "off", run)
        check("ferramenta saindo 2 e leitura interna errada: as duas causas aparecem separadas",
              result.checks.get("tool") == 2 and result.checks.get("probes") == 1)
    with tempfile.TemporaryDirectory() as tmp, silent():
        run = scripted_run(tool_reply=(1, "FIXTURE saiu antes de apresentar\n"))
        result = run_mode(make_config(tmp), "off", run)
        check("sem leitura interna gravada (a fixture nem chegou la): nada a julgar, so a ferramenta",
              result.checks == {"tool": 1} and run.calls_of("image_probe.py") == [])
    with tempfile.TemporaryDirectory() as tmp, silent():
        run = scripted_run(tool_effect=tool_writing_readback("on"), tool_reply=ABSENT_REPLY)
        result = run_mode(make_config(tmp), "on", run)
        check("modo on com ausencia declarada nao julga leitura nenhuma", result.status == "absent"
              and run.calls_of("image_probe.py") == [])


# The decided table (D-W8-45), written here by hand and NOT read from the copy in win32_capture_protocol.py,
# so that a swapped pair in the copy is caught; the C++ table is the source and check_sibling_lists.py
# keeps the copy equal to it.
DECIDED_VERDICTS = ((10, "janelas=0", "JANELAS"), (11, "INVISIVEL", "INVISIVEL"), (12, "ICONICA", "ICONICA"),
                    (13, "FORA DA TELA", "FORA_DA_TELA"), (14, "OCLUIDA por classe=Progman", "OCLUIDA"),
                    (15, "CAPTURA RECUSADA mecanismo=bitblt erro=5", "CAPTURA_RECUSADA"))


def selftest_verdict_codes():
    check("a copia da tabela do modulo e a decidida, codigo por codigo",
          VERDICT_NAME_BY_CODE == {code: name for code, _, name in DECIDED_VERDICTS})
    for code, line, name in DECIDED_VERDICTS:
        check(f"codigo {code} com a linha 'veredito: {line}' e o veredito {name}",
              classify_tool_run("off", code, f"win32_window_capture: veredito: {line}\n") == "refused"
              and verdict_name(code) == name)
    check("o mesmo codigo vale no modo on",
          classify_tool_run("on", 11, "veredito: INVISIVEL\n") == "refused")


def selftest_code_and_line_must_agree():
    check("codigo conhecido com a linha de OUTRO veredito e incoerencia, nunca aceito",
          classify_tool_run("off", 11, "veredito: OCLUIDA por classe=Progman\n") == "incoherent"
          and classify_tool_run("off", 14, "veredito: INVISIVEL\n") == "incoherent")
    check("codigo conhecido SEM linha veredito e incoerencia",
          classify_tool_run("off", 11, "janelas=1 visivel=0\n") == "incoherent")
    check("vale a ULTIMA linha veredito (a primeira concordando nao salva)",
          classify_tool_run("off", 11, "veredito: INVISIVEL\nveredito: ICONICA\n") == "incoherent")
    check("o codigo 13 com a linha FORA_DA_TELA (com sublinhado) tambem e incoerencia: a linha tem espacos",
          classify_tool_run("off", 13, "veredito: FORA_DA_TELA\n") == "incoherent")


def selftest_unknown_and_reserved_codes():
    check("codigo fora da tabela e desconhecido (3, 9, 16, 255), nunca veredito",
          all(classify_tool_run("off", code, "veredito: INVISIVEL\n") == "unknown" for code in (3, 9, 16, 255)))
    check("2 nunca e aceito como veredito, mesmo com a linha",
          classify_tool_run("off", 2, "veredito: INVISIVEL\n") == "failed")
    check("1, 124 e 127 seguem sendo falha",
          all(classify_tool_run("off", code, "veredito: INVISIVEL\n") == "failed" for code in (1, 124, 127)))


def selftest_motivo_and_codigo_are_printed():
    with tempfile.TemporaryDirectory() as tmp:
        captured = io.StringIO()
        with contextlib.redirect_stdout(captured):
            run_all(make_config(tmp), scripted_run(tool_reply=(11, "veredito: INVISIVEL\n")))
        text = captured.getvalue()
        check("o driver imprime motivo=INVISIVEL codigo=11 na linha de veredito do modo",
              "verdict mode=off motivo=INVISIVEL codigo=11" in text)
        check("incoerencia imprime motivo=INCOERENTE com o codigo",
              "motivo=INCOERENTE codigo=11" in _run_all_text(tool_reply=(11, "veredito: ICONICA\n")))
        check("codigo desconhecido imprime motivo=CODIGO_DESCONHECIDO",
              "motivo=CODIGO_DESCONHECIDO codigo=3" in _run_all_text(tool_reply=(3, "x\n")))


def selftest_incoherent_and_unknown_reject_the_driver():
    """R3-1: a status that is not a pass must make run_all itself answer False, not only be printed."""
    with tempfile.TemporaryDirectory() as tmp, silent():
        incoherent = run_all(make_config(tmp), scripted_run(tool_reply=(11, "veredito: ICONICA\n")))
    with tempfile.TemporaryDirectory() as tmp, silent():
        unknown = run_all(make_config(tmp), scripted_run(tool_reply=(3, "veredito: INVISIVEL\n")))
    with tempfile.TemporaryDirectory() as tmp, silent():
        refused = run_all(make_config(tmp), scripted_run(tool_reply=(11, "veredito: INVISIVEL\n")))
    check("run_all reprova codigo e linha discordando (INCOERENTE), codigo desconhecido e veredito de captura",
          incoherent is False and unknown is False and refused is False)
    for status in ("incoherent", "unknown", "refused", "failed"):
        check(f"passed() e falso para o status {status}, mesmo com todas as verificacoes em zero",
              not mode_result("off", status, {"tool": 0}).passed())


def _run_all_text(tool_reply):
    with tempfile.TemporaryDirectory() as tmp:
        captured = io.StringIO()
        with contextlib.redirect_stdout(captured):
            run_all(make_config(tmp), scripted_run(tool_reply=tool_reply))
        return captured.getvalue()


def selftest_capture_verdict_exit():
    """D-W8-45: a capture verdict leaves with ITS OWN code (10 to 15), never the tool's own failure
    (2), the fixture's (1), a timeout (124) or an impossible run (127)."""
    with tempfile.TemporaryDirectory() as tmp, silent():
        pairs = tool_writing({"printwindow": 1})

        def effect(command):
            tool_writing_readback()(command)
            pairs(command)
        run = scripted_run(tool_effect=effect, tool_reply=(15, "veredito: CAPTURA RECUSADA mecanismo=bitblt erro=5\n"),
                           outputs={"capture_vs_readback.py": GOOD_COMPARE})
        result = run_mode(make_config(tmp), "off", run)
        compares = run.calls_of("capture_vs_readback.py")
        check("veredito de captura: o modo reprova, a leitura interna e julgada e o PrintWindow e comparado",
              result.status == "refused" and not result.passed() and result.checks.get("tool") == 15
              and result.checks.get("probes") == 0 and result.checks.get("compare_printwindow") == 0
              and len(compares) == 1 and compares[0][3].endswith("printwindow")
              and (result.motivo, result.codigo) == ("CAPTURA_RECUSADA", 15))
    with tempfile.TemporaryDirectory() as tmp, silent():
        run = scripted_run(tool_effect=tool_writing_readback(), tool_reply=(12, "veredito: ICONICA\n"))
        result = run_mode(make_config(tmp), "off", run)
        check("veredito de captura sem par de PrintWindow (iconica): nada a comparar, so a leitura interna",
              result.status == "refused" and "compare_printwindow" not in result.checks
              and run.calls_of("capture_vs_readback.py") == [])


# A task in one of these states is already dead: Z (zombie, not reaped yet) and X or x (EXIT_DEAD, visible in /proc
# for an instant while the parent reaps it).
DEAD_STATES = ("Z", "X", "x")


def stat_is_alive(read_stat):
    """Judges the text of /proc/<pid>/stat as `read_stat` returns it. OSError means the process is gone (ENOENT at the
    open, ESRCH between the open and the read)."""
    try:
        state = read_stat().rsplit(")", 1)[1].split()[0]
    except OSError:
        return False
    return state not in DEAD_STATES


def process_alive(pid):
    """Without ever signalling it: os.kill(pid, 0) TERMINATES the process on Windows."""
    if sys.platform == "win32":
        listing = subprocess.run(["tasklist", "/FI", f"PID eq {pid}"], capture_output=True, text=True, check=False)
        return str(pid) in listing.stdout
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    except PermissionError:
        return True
    # a zombie answers kill(0) but is dead; the process can also vanish between the two reads
    return stat_is_alive(Path(f"/proc/{pid}/stat").read_text)


def still_alive_after(pid, alive, seconds=5.0, step=0.1):
    """Waits until `alive(pid)` is False or the time passes. Returns the LAST observation."""
    deadline = time.monotonic() + seconds
    while True:
        living = alive(pid)
        if not living or time.monotonic() >= deadline:
            return living
        time.sleep(step)


def grandchild_fate(grandchild, alive):
    """Which way the tree check came out, so a failed run names its cause: the grandchild never wrote its
    PID (the parent died before starting it), or the grandchild outlived the deadline."""
    if grandchild == 0:
        return "o neto nunca gravou o PID"
    return "o neto ficou vivo" if alive else "o neto morreu"


SLEEPER = "import time; time.sleep(20)"


def selftest_process_death_reading():
    # RUN-CAPTURE-WIN32-SELFTEST-FLAKE: the two ways the tree control called a dead grandchild alive.
    check("processo morto: lido do stat, Z, X e x contam como mortos; S, R e D como vivos",
          [stat_is_alive(lambda text=f"7 (a) b) {state} 1 1": text) for state in "ZXxSRD"]
          == [False, False, False, True, True, True])

    def vanished():
        raise ProcessLookupError(3, "simulado: ESRCH entre abrir e ler")

    check("processo morto: sumir entre abrir e ler (ESRCH) conta como morto", stat_is_alive(vanished) is False)
    check("espera do neto: um processo que segue vivo ate o prazo ainda reprova",
          still_alive_after(1, lambda _pid: True, seconds=0.2, step=0.05) is True)
    answers = iter([False, True])
    check("espera do neto: a observacao que viu o processo morto decide, sem segunda leitura",
          still_alive_after(1, lambda _pid: next(answers)) is False)


def selftest_timeout_keeps_child_output():
    # No process is started: the double times out once and then hands over what the child had printed.
    class hung_child:
        calls = 0

        def __init__(self, *_args, **_kwargs):
            self.returncode = None

        def communicate(self, timeout=None):
            hung_child.calls += 1
            if hung_child.calls == 1:
                raise subprocess.TimeoutExpired("double", timeout)
            return "printed before the hang\n", None

    real_popen, real_kill = subprocess.Popen, win32_capture_process.kill_tree
    subprocess.Popen, win32_capture_process.kill_tree = hung_child, lambda _process: None
    try:
        code, output = run_process(["double"], timeout=1)
    finally:
        subprocess.Popen, win32_capture_process.kill_tree = real_popen, real_kill
    _check_child("run_process: no 124 a saida do filho e guardada depois da mensagem do prazo",
                 code == 124 and "timeout after 1 s" in output and "printed before the hang" in output, output)


def selftest_run_process():
    code, output = run_process([sys.executable, "-c", "import sys; print('hello'); sys.exit(3)"])
    _check_child("run_process: devolve o codigo e a saida do filho", code == 3 and "hello" in output, output)
    started = time.monotonic()
    code, output = run_process([sys.executable, "-c", SLEEPER], timeout=0.5)
    _check_child("run_process: filho que nao termina vira 124 dentro do prazo",
                 code == 124 and time.monotonic() - started < 10, output)
    _check_child("run_process: a mensagem do 124 nomeia o prazo", "timeout after 0.5 s" in output, output)
    code, output = run_process(["/nonexistent/no-such-tool.exe"])
    _check_child("run_process: programa inexistente vira 127 (nunca 0, nunca excecao)",
                 code == 127 and "cannot run" in output, output)
    with tempfile.TemporaryDirectory() as tmp:
        pid_file = Path(tmp) / "grandchild.pid"
        parent = ("import subprocess, sys, time; "
                  f"g = subprocess.Popen([sys.executable, '-c', {SLEEPER!r}]); "
                  f"open({str(pid_file)!r}, 'w').write(str(g.pid)); time.sleep(20)")
        # The risk the review named (A4): the child's own child inherits the pipe, so killing only the child
        # leaves the pipe open and a plain Windows subprocess.run keeps waiting for its EOF. The tree must die.
        started = time.monotonic()
        code, output = run_process([sys.executable, "-c", parent], timeout=1.5)
        elapsed = time.monotonic() - started
        _check_child(f"run_process: neto que segura o tubo nao pendura o executor (124 em {elapsed:.1f} s, teto 12 s)",
                     code == 124 and elapsed < 12, output)
        grandchild = int(pid_file.read_text()) if pid_file.is_file() else 0
        alive = grandchild != 0 and still_alive_after(grandchild, process_alive)
        _check_child(f"run_process: o prazo estourado mata a ARVORE ({grandchild_fate(grandchild, alive)})",
                     grandchild != 0 and not alive, output)


class real_helpers_run:
    """Real helpers, and the tool double playing `effect` for any mode (exit 0)."""

    def __init__(self, effect):
        self.effect = effect

    def __call__(self, command):
        if command[0] != "TOOL":
            return run_process(command)
        self.effect(command)
        return 0, "tool ok\n"


def selftest_absence_needs_the_declared_line_and_an_exact_exit():
    only_exit = "fixture exit=77\n"
    check("on com fixture exit=77 mas SEM a linha de ausencia declarada falha",
          classify_tool_run("on", TOOL_FIXTURE_FAILED, only_exit) == "failed")
    check("on com a linha mas com fixture exit=7712 (prefixo de 77) falha",
          classify_tool_run("on", TOOL_FIXTURE_FAILED, f"{ABSENCE_LINE}\nfixture exit=7712\n") == "failed")
    check("on com a linha e o fim de linha certo, com prefixo da ferramenta, e ausencia",
          classify_tool_run("on", TOOL_FIXTURE_FAILED,
                            f"{ABSENCE_LINE}\nwin32_window_capture: fixture exit=77\n") == "absent")


def selftest_each_mode_uses_its_own_probe_file():
    """off's file is WRONG for this frame and on's is right: only a run that reads the file of ITS
    mode can pass (a driver that always read the off file would reject a good `on`)."""
    with tempfile.TemporaryDirectory() as tmp, silent():
        config = make_config(tmp)
        config.probes_dir.mkdir()
        (config.probes_dir / "capture_known_color_probes_off.txt").write_text("0 0 FFFFFFFF\n")
        (config.probes_dir / "capture_known_color_probes_on.txt").write_text(PROBES)
        result = run_mode(config, "on", real_helpers_run(real_frame_tool()))
        check("modo on que roda e julgado com o arquivo de sondas do on (e passa)",
              result.status == "ran" and result.passed())
        result = run_mode(config, "off", real_helpers_run(real_frame_tool()))
        check("modo off que roda e julgado com o arquivo do off (e reprova com ele errado)",
              result.status == "ran" and result.checks.get("probes") == 1)


CONTROL_NAME_PREFIX = "selftest_"

# The binding constructs of the language, from The Python Language Reference, section 4.2.1 "Binding of names"
# (https://docs.python.org/3/reference/executionmodel.html). Type parameter lists exist since Python 3.12; the
# names are looked up so this module still imports on an older interpreter, where parsing the table's rows written
# in that syntax raises SyntaxError and stops the selftest loudly (GL-40).
TYPE_PARAMETER_NODES = tuple(getattr(ast, name) for name in ("TypeVar", "ParamSpec", "TypeVarTuple")
                             if hasattr(ast, name))


def bound_names(node):
    """The names one AST node binds, for every construct of section 4.2.1: formal parameters, class and function
    definitions, assignment targets (assignment, augmented and annotated assignment, assignment expression, for,
    with, comprehension and type statement all reach here as a Name in store context through ast.walk), the except
    and except* clause, the as-pattern and capture patterns, import, import *, type parameter lists and del; plus
    two forms that bind outside the plain name: an attribute in store context, and global or nonlocal."""
    if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)):
        return [node.name]
    if isinstance(node, (ast.Name, ast.Attribute)) and isinstance(node.ctx, (ast.Store, ast.Del)):
        return [node.id if isinstance(node, ast.Name) else node.attr]
    if isinstance(node, ast.arg):
        return [node.arg]
    if isinstance(node, (ast.Import, ast.ImportFrom)):
        return [alias.asname or alias.name.split(".")[0] for alias in node.names]
    if isinstance(node, (ast.Global, ast.Nonlocal)):
        return list(node.names)
    if isinstance(node, (ast.ExceptHandler, ast.MatchAs, ast.MatchStar) + TYPE_PARAMETER_NODES) and node.name:
        return [node.name]
    if isinstance(node, ast.MatchMapping) and node.rest:
        return [node.rest]
    return []


def is_dispatch(node, sibling):
    """The one sanctioned binding (D-W8-185): `from <this module> import selftest_main`, no alias."""
    return (isinstance(node, ast.ImportFrom) and node.module == sibling and len(node.names) == 1
            and node.names[0].name == "selftest_main" and node.names[0].asname is None)


def is_control_name(name):
    """A control name (D-W8-137, D-W8-206): CHECKS, selftest_*, or `*`, which binds every name of a module."""
    return name in ("CHECKS", "*") or name.startswith(CONTROL_NAME_PREFIX)


def driver_control_bindings(source, sibling):
    """(controls, dispatches) of a driver's source: every binding with a control name, anywhere in the tree
    (ast.walk, so nesting hides nothing), apart from the sanctioned dispatch, which is counted on its own. Not seen,
    declared: names made at run time (setattr, globals(), exec), which no static reading can see."""
    controls, dispatches = [], 0
    for node in ast.walk(ast.parse(source)):
        if is_dispatch(node, sibling):
            dispatches += 1
            continue
        controls += [name for name in bound_names(node) if is_control_name(name)]
    return sorted(controls), dispatches


# One row per construct of section 4.2.1, each naming the item it covers, with the result fixed before the run
# (D-W8-346). A construct the reference lists and this table lacks is a defect; a binding the reference does not
# list is outside the rule.
BINDING_FORMS = [
    ("def f(selftest_p): pass", ["selftest_p"], 0, "formal parameters"),
    ("def f(*CHECKS): pass", ["CHECKS"], 0, "formal parameters"),
    ("f = lambda selftest_q: 0", ["selftest_q"], 0, "formal parameters"),
    ("class selftest_g: pass", ["selftest_g"], 0, "class definitions"),
    ("def selftest_a(): pass", ["selftest_a"], 0, "function definitions"),
    ("async def selftest_z(): pass", ["selftest_z"], 0, "function definitions"),
    ("if True:\n    def selftest_b(): pass", ["selftest_b"], 0, "function definitions"),
    ("(selftest_e := 1)", ["selftest_e"], 0, "assignment expressions"),
    ("CHECKS = []", ["CHECKS"], 0, "targets: assignment"),
    ("CHECKS, _u = [], 0", ["CHECKS"], 0, "targets: assignment"),
    ("*CHECKS, = [1]", ["CHECKS"], 0, "targets: assignment"),
    ("CHECKS += []", ["CHECKS"], 0, "targets: assignment"),
    ("CHECKS: list = []", ["CHECKS"], 0, "targets: assignment"),
    ("for selftest_c in []: pass", ["selftest_c"], 0, "targets: for loop header"),
    ("[0 for selftest_h in []]", ["selftest_h"], 0, "targets: for loop header"),
    ("with open(__file__) as selftest_d: pass", ["selftest_d"], 0, "targets: as in a with statement"),
    ("try:\n    pass\nexcept Exception as selftest_j:\n    pass", ["selftest_j"], 0, "targets: except clause"),
    ("try:\n    pass\nexcept* Exception as selftest_k:\n    pass", ["selftest_k"], 0, "targets: except* clause"),
    ("match 1:\n    case 1 as selftest_l:\n        pass", ["selftest_l"], 0, "targets: as-pattern"),
    ("match 1:\n    case selftest_i:\n        pass", ["selftest_i"], 0, "targets: capture pattern"),
    ("match []:\n    case [*selftest_m]:\n        pass", ["selftest_m"], 0, "targets: capture pattern"),
    ("match {}:\n    case {**selftest_n}:\n        pass", ["selftest_n"], 0, "targets: capture pattern"),
    ("import os as selftest_f", ["selftest_f"], 0, "import statements"),
    ("import selftest_r.sub", ["selftest_r"], 0, "import statements"),
    ("from os import path as CHECKS", ["CHECKS"], 0, "import statements"),
    ("from OTHER import selftest_main", ["selftest_main"], 0, "import statements"),
    ("from SIBLING import selftest_main as selftest_main", ["selftest_main"], 0, "import statements"),
    ("from SIBLING import selftest_main, CHECKS", ["CHECKS", "selftest_main"], 0, "import statements"),
    ("from SIBLING import *", ["*"], 0, "import *"),
    ("from OTHER import *", ["*"], 0, "import *"),
    ("from . import CHECKS", ["CHECKS"], 0, "import statements"),
    ("from .raw import *", ["*"], 0, "import *"),
    ("type CHECKS = int", ["CHECKS"], 0, "type statements"),
    ("def f[selftest_t](): pass", ["selftest_t"], 0, "type parameter lists"),
    ("class C[*selftest_u]: pass", ["selftest_u"], 0, "type parameter lists"),
    ("def g[**selftest_v](): pass", ["selftest_v"], 0, "type parameter lists"),
    ("CHECKS = 1\ndel CHECKS", ["CHECKS", "CHECKS"], 0, "del target"),
    ("def f():\n    global CHECKS\n    CHECKS = []", ["CHECKS", "CHECKS"], 0, "global (outside the list)"),
    ("import sys\nsys.modules[__name__].CHECKS = []", ["CHECKS"], 0, "attribute target (outside the list)"),
    ("from SIBLING import selftest_main", [], 1, "the sanctioned dispatch"),
    ("", [], 0, "empty source"),
    ("x = 1", [], 0, "no control"),
]


def driver_layout_ok(controls, dispatches):
    """The decided layout (D-W8-137, D-W8-185, D-W8-206): no control in the driver, and the dispatch exactly once.
    Zero dispatches is also how an empty or unread driver looks, so it fails too (GL-40: a scan of nothing)."""
    return not controls and dispatches == 1


# The verdict over (controls, dispatches), fixed before the run.
LAYOUT_CASES = [(([], 1), True), (([], 0), False), ((["CHECKS"], 1), False), (([], 2), False)]


def selftest_driver_keeps_no_controls():
    sibling = Path(__file__).stem
    forms_wrong = [f"{item}: {source}" for source, controls, dispatches, item in BINDING_FORMS
                   if driver_control_bindings(source.replace("SIBLING", sibling), sibling) != (controls, dispatches)]
    layout_wrong = [str(case) for case, want in LAYOUT_CASES if driver_layout_ok(*case) != want]
    check(f"as formas de ligacao da secao 4.2.1 e o veredito: formas={len(BINDING_FORMS)} casos={len(LAYOUT_CASES)}, "
          "erradas: " + (" | ".join(forms_wrong + layout_wrong) or "nenhuma"),
          len(BINDING_FORMS) == 42 and len(LAYOUT_CASES) == 4 and not forms_wrong and not layout_wrong)
    controls, dispatches = driver_control_bindings(DRIVER_SCRIPT.read_text(encoding="utf-8"), sibling)
    check(f"o driver nao define controles e despacha uma vez (D-W8-137, D-W8-206): controles="
          f"{', '.join(controls) or 'nenhum'} despachos={dispatches}", driver_layout_ok(controls, dispatches))


def selftest_main():
    selftest_classification()
    selftest_clean_output()
    selftest_exact_modes()
    selftest_measured_lines()
    selftest_title_matches_the_fixture()
    selftest_tool_command()
    selftest_tool_receives_the_driver_budgets()
    selftest_budgets_are_coherent()
    selftest_occlude_reaches_only_the_tool()
    selftest_count_pairs()
    selftest_count_pairs_skips_directory_link()
    selftest_count_pairs_rejects_real_dir_and_broken_link()
    selftest_declared_skip_is_not_counted_ok()
    selftest_vinculo_recusado_pinned_by_name()
    selftest_vinculo_forjado_nao_passa()
    selftest_vinculo_forjado_parcial_nao_passa()
    selftest_predicados_do_filho()
    selftest_pulado_fora_da_contagem()
    selftest_check_capture_pairs_names_the_caller()
    selftest_wiring_all_clean()
    selftest_wiring_each_part_counts()
    selftest_real_helpers_end_to_end()
    selftest_tool_evidence_reaches_the_log()
    selftest_internal_reading_is_judged_even_when_the_tool_fails()
    selftest_capture_verdict_exit()
    selftest_verdict_codes()
    selftest_code_and_line_must_agree()
    selftest_unknown_and_reserved_codes()
    selftest_motivo_and_codigo_are_printed()
    selftest_incoherent_and_unknown_reject_the_driver()
    selftest_process_death_reading()
    selftest_timeout_keeps_child_output()
    selftest_run_process()
    selftest_absence_needs_the_declared_line_and_an_exact_exit()
    selftest_each_mode_uses_its_own_probe_file()
    selftest_process_level()
    selftest_driver_keeps_no_controls()
    print(f"selftest: {len(CHECKS)} controles OK")
    skipped_names = ", ".join(DECLARED_SKIPS)
    print(f"selftest: vinculos: {len(LINK_OK)} ok, {len(DECLARED_SKIPS)} PULADO(s) declarado(s), fora dos controles OK"
          + (f" ({skipped_names})" if DECLARED_SKIPS else ""))
    if os.name == "posix" and not LINK_OK and set(LINK_CONTROLS) <= set(DECLARED_SKIPS):
        print(f"selftest: VINCULO-RECUSADO-NUM-POSIX: {MOTIVO_TODOS_PULADOS} (reprova: nada foi provado) FALHOU", file=sys.stderr)
        sys.exit(1)
