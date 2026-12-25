#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_exit_code_sabotage.py - FAIL-EXIT-CODE-FAMILY, slice F1 (GODS_LAWS.md GL-27, GL-40).
#
# WHAT IT PROVES: a gate of tests/tools/ whose --selftest is registered in tests/CMakeLists.txt
# must turn RED when the exit code of its real mode is sabotaged. Each sabotage is applied to a
# COPY of the tracked tree (an arena under TMPDIR, never the working tree), one at a time:
#   S2: a prologue at the top of the copied gate makes every exit of the process, outside
#       --selftest, return 0. A selftest that runs the real mode in a child process sees 0.
#   S1: one constant non-zero exit site at a time (sys.exit / exit / os._exit / SystemExit with a
#       constant argument), outside the functions named selftest*. The dispatch sys.exit(main())
#       is not a site: its argument is a call, and it is the channel of the selftest itself.
# RED is the verdict of ctest: return code != 0, or FAIL_REGULAR_EXPRESSION matching the output.
#
# OUTCOMES: killed_s2 (S2 red); killed_s1 (every S1 site red); survivor (green at base and not
# killed: a site that survives is a code path the selftest does not guard); unproven (red or
# timeout at base, or a CMake variable without value; reported, never counted as survivor);
# excluded (declared in the baseline; runs only in the container CI).
#
# RATCHET: tests/tools/exit_code_sabotage_baseline.txt lists the survivors and may only shrink:
#   - a survivor missing from the list fails (a new gate without an exit-code control);
#   - a listed gate that no longer survives fails ("baseline obsoleto": remove the line);
#   - the list must match SURVIVOR_COUNT, declared in the same file. Limit: a PR that
#     edits both lines together passes this check; only review sees that growth. Regenerating the
#     list is a deliberate cleanup PR, never a CI step.
# Each EXCLUDED line must name a registered gate, or it is obsolete.
#
# The file of a gate is restored after its sabotage, and the restore is checked by sha256.
# The arena is a copy with its own git index, because some gates call git ls-files on their root.
# Universe: tracked tests/tools/*.py whose ctest registration runs --selftest (same matching as
# check_selftest_orphan.py). An empty universe or zero proven gates fails (GL-40).
#
# Usage:
#   check_exit_code_sabotage.py --check <repository-root>
#   check_exit_code_sabotage.py --selftest

import ast
import contextlib
import hashlib
import io
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from collections import Counter, namedtuple

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import check_selftest_orphan as orphan  # noqa: E402 (same directory; works under python -I)

SCRIPT_NAME = "check_exit_code_sabotage.py"
TOOLS_REL = "tests/tools"
CMAKE_REL = "tests/CMakeLists.txt"
BASELINE_REL = "tests/tools/exit_code_sabotage_baseline.txt"
RUN_TIMEOUT_S = 60
EXIT_NAMES = frozenset(("exit", "_exit", "SystemExit"))
PROVEN_STATES = frozenset(("killed_s2", "killed_s1", "survivor"))

PROLOGUE = (
    b"import atexit as _meta_atexit, os as _meta_os, sys as _meta_sys\n"
    b"if '--selftest' not in _meta_sys.argv:\n"
    b"    def _meta_zero():\n"
    b"        for _meta_stream in (_meta_sys.stdout, _meta_sys.stderr):\n"
    b"            try:\n"
    b"                _meta_stream.flush()\n"
    b"            except Exception:\n"
    b"                pass\n"
    b"        _meta_os._exit(0)\n"
    b"    _meta_atexit.register(_meta_zero)\n"
)

GREEN, RED, TIMEOUT = "green", "red", "timeout"
Site = namedtuple("Site", "owner line col end_col")
Registration = namedtuple("Registration", "name command pattern")
Outcome = namedtuple("Outcome", "rel state detail restored")
Baseline = namedtuple("Baseline", "declared survivors excluded problems")

# Fake gates used only by --selftest. English identifiers; each one plants one behavior.
GATE_SOURCES = {
    # S2 kills it (child real run exits 3; zeroed, the selftest sees 0), S1 kills it too.
    "gate_kills": (
        "import subprocess\n"
        "import sys\n\n"
        "def real_main():\n"
        "    if '--caso-ruim' in sys.argv:\n"
        "        sys.exit(3)\n"
        "    sys.exit(0)\n\n"
        "def selftest():\n"
        "    run = subprocess.run([sys.executable, __file__, '--caso-ruim'], capture_output=True)\n"
        "    if run.returncode == 0:\n"
        "        print('FALHOU: caso ruim passou')\n"
        "        sys.exit(1)\n"
        "    print('selftest: 1 controle OK')\n"
        "    sys.exit(0)\n\n"
        "if __name__ == '__main__':\n"
        "    selftest() if '--selftest' in sys.argv else real_main()\n"
    ),
    # Survives: the selftest never reaches the real exit site, and S2 does not touch the selftest.
    "gate_survives": (
        "import sys\n\n"
        "def real_main():\n"
        "    sys.exit(2)\n\n"
        "def selftest():\n"
        "    print('selftest: 1 controle OK')\n"
        "    sys.exit(0)\n\n"
        "if __name__ == '__main__':\n"
        "    selftest() if '--selftest' in sys.argv else real_main()\n"
    ),
    # S2 survives (in-process selftest), S1 kills it: the only exit site is inside decide().
    "gate_s1": (
        "import sys\n\n"
        "def decide(bad):\n"
        "    if bad:\n"
        "        sys.exit(3)\n"
        "    return 0\n\n"
        "def selftest():\n"
        "    try:\n"
        "        decide(True)\n"
        "    except SystemExit as stop:\n"
        "        if stop.code in (0, None):\n"
        "            print('FALHOU: caso ruim passou')\n"
        "            sys.exit(1)\n"
        "    print('selftest: 1 controle OK')\n"
        "    sys.exit(0)\n\n"
        "if __name__ == '__main__':\n"
        "    selftest() if '--selftest' in sys.argv else sys.exit(decide(False))\n"
    ),
    # Killed by S2 only: the real exit code comes from a call, so there is no constant site for S1.
    "gate_s2only": (
        "import subprocess\n"
        "import sys\n\n"
        "def _code():\n"
        "    return 3\n\n"
        "def real_main():\n"
        "    sys.exit(_code())\n\n"
        "def selftest():\n"
        "    run = subprocess.run([sys.executable, __file__], capture_output=True)\n"
        "    if run.returncode == 0:\n"
        "        print('FALHOU: codigo de saida zero')\n"
        "        sys.exit(1)\n"
        "    print('selftest: 1 controle OK')\n"
        "    sys.exit(0)\n\n"
        "if __name__ == '__main__':\n"
        "    selftest() if '--selftest' in sys.argv else real_main()\n"
    ),
    # Red only by FAIL_REGULAR_EXPRESSION: rc 0 in the sabotaged run, but the selftest prints FALHOU.
    "gate_regex": (
        "import subprocess\n"
        "import sys\n\n"
        "def real_main():\n"
        "    sys.exit(3)\n\n"
        "def selftest():\n"
        "    run = subprocess.run([sys.executable, __file__], capture_output=True)\n"
        "    if run.returncode != 3:\n"
        "        print('FALHOU: codigo de saida errado')\n"
        "    print('selftest: 1 controle OK')\n"
        "    sys.exit(0)\n\n"
        "if __name__ == '__main__':\n"
        "    selftest() if '--selftest' in sys.argv else real_main()\n"
    ),
    # Survives unless the prologue reaches the --selftest run: the child runs in selftest mode and must keep 4.
    "gate_prologo": (
        "import subprocess\n"
        "import sys\n\n"
        "def selftest():\n"
        "    if '--filho' in sys.argv:\n"
        "        sys.exit(4)\n"
        "    run = subprocess.run([sys.executable, __file__, '--selftest', '--filho'], capture_output=True)\n"
        "    if run.returncode != 4:\n"
        "        print('FALHOU: prologo entrou no --selftest')\n"
        "        sys.exit(1)\n"
        "    print('selftest: 1 controle OK')\n"
        "    sys.exit(0)\n\n"
        "if __name__ == '__main__':\n"
        "    selftest() if '--selftest' in sys.argv else sys.exit(0)\n"
    ),
    # Red at base: its own selftest fails, so it is not proven.
    "gate_red": (
        "import sys\n"
        "if '--selftest' in sys.argv:\n"
        "    print('FALHOU: falha de base')\n"
        "    sys.exit(1)\n"
        "sys.exit(0)\n"
    ),
}


def read_bytes(path):
    with open(path, "rb") as handle:
        return handle.read()


def write_bytes(path, data):
    with open(path, "wb") as handle:
        handle.write(data)


def sha256(data):
    return hashlib.sha256(data).hexdigest()


# --- enumeration and registration (ctest is the source of truth) ----------


def git_tracked(root):
    result = subprocess.run(["git", "-C", root, "ls-files", "-z"], capture_output=True, check=False)
    if result.returncode != 0:
        return None
    return [item.decode("utf-8", "surrogateescape") for item in result.stdout.split(b"\0") if item]


def tracked_tools(files):
    return sorted(rel for rel in files if rel.endswith(".py") and os.path.dirname(rel) == TOOLS_REL)


def substitute(token, arena):
    values = {
        "${GLINTFX_PYTHON3_EXECUTABLE}": sys.executable,
        "${CMAKE_COMMAND}": shutil.which("cmake") or "cmake",
        "${CMAKE_CURRENT_SOURCE_DIR}": os.path.join(arena, "tests"),
        "${PROJECT_SOURCE_DIR}": arena,
        "${CMAKE_SOURCE_DIR}": arena,
    }
    for key, value in values.items():
        token = token.replace(key, value)
    return token


def find_registration(blocks, cmake_text, rel, arena):
    for block in blocks:
        if not orphan.block_registers_tool(block, rel, "--selftest"):
            continue
        tokens = [token for token in shlex.split(block.replace("\n", " ")) if token != ")"]
        name = tokens[tokens.index("NAME") + 1]
        command = [substitute(token, arena) for token in tokens[tokens.index("COMMAND") + 1:]]
        match = re.search(r"set_tests_properties\(\s*" + re.escape(name)
                          + r"\b[^)]*?FAIL_REGULAR_EXPRESSION\s+\"([^\"]+)\"", cmake_text)
        pattern = re.compile(match.group(1)) if match else None
        return Registration(name, command, pattern)
    return None


# --- sabotage (bytes; ast columns are byte offsets) ------------------------


def is_prologue_safe(node):
    if isinstance(node, ast.ImportFrom) and node.module == "__future__":
        return True
    return (isinstance(node, ast.Expr) and isinstance(node.value, ast.Constant)
            and isinstance(node.value.value, str))


def with_prologue(source):
    body = ast.parse(source).body
    index = 0
    while index < len(body) and is_prologue_safe(body[index]):
        index += 1
    lines = source.splitlines(keepends=True)
    at = body[index].lineno - 1 if index < len(body) else len(lines)
    return b"".join(lines[:at]) + PROLOGUE + b"".join(lines[at:])


def is_exit_call(call):
    func = call.func
    if isinstance(func, ast.Attribute) and isinstance(func.value, ast.Name) and func.value.id in ("sys", "os"):
        return func.attr in EXIT_NAMES
    return isinstance(func, ast.Name) and func.id in EXIT_NAMES


def is_selftest_owner(name):
    return name is not None and name.lstrip("_").startswith("selftest")


def exit_sites(source):
    sites = []

    def walk(node, owner):
        for child in ast.iter_child_nodes(node):
            child_owner = child.name if isinstance(child, (ast.FunctionDef, ast.AsyncFunctionDef)) else owner
            if isinstance(child, ast.Call) and child.args and is_exit_call(child) \
                    and not is_selftest_owner(child_owner):
                arg = child.args[0]
                if isinstance(arg, ast.Constant) and arg.value not in (0, None, False):
                    sites.append(Site(child_owner or "<modulo>", arg.lineno, arg.col_offset, arg.end_col_offset))
            walk(child, child_owner)

    walk(ast.parse(source), None)
    return sites


def mutate(source, site):
    lines = source.splitlines(keepends=True)
    line = lines[site.line - 1]
    lines[site.line - 1] = line[:site.col] + b"0" + line[site.end_col:]
    return b"".join(lines)


# --- one gate: base, S2, S1 sites, restore ---------------------------------


def run_once(command, pattern, cwd):
    try:
        proc = subprocess.run(command, capture_output=True, cwd=cwd, timeout=RUN_TIMEOUT_S, check=False)
    except subprocess.TimeoutExpired:
        return TIMEOUT
    if proc.returncode != 0:
        return RED
    if pattern is not None and pattern.search((proc.stdout + proc.stderr).decode("utf-8", "replace")):
        return RED
    return GREEN


def sweep_gate(arena, rel, registration):
    path = os.path.join(arena, rel)
    original = read_bytes(path)
    original_hash = sha256(original)
    if any("${" in token for token in registration.command):
        return Outcome(rel, "unproven", "variavel do CMake sem valor", True)
    base = run_once(registration.command, registration.pattern, arena)
    if base != GREEN:
        return Outcome(rel, "unproven", f"base {base}", True)
    sites = exit_sites(original)
    s2, s1 = None, []
    try:
        write_bytes(path, with_prologue(original))
        s2 = run_once(registration.command, registration.pattern, arena)
        for site in sites:
            write_bytes(path, mutate(original, site))
            s1.append(run_once(registration.command, registration.pattern, arena))
    finally:
        write_bytes(path, original)
    restored = sha256(read_bytes(path)) == original_hash
    if s2 == TIMEOUT or TIMEOUT in s1:
        return Outcome(rel, "unproven", "timeout na sabotagem", restored)
    alive = [str(site.line) for site, verdict in zip(sites, s1) if verdict != RED]
    detail = f"S2={s2} S1_sitios={len(sites)} S1_vivos_nas_linhas={','.join(alive) or '-'}"
    if s2 == RED:
        return Outcome(rel, "killed_s2", detail, restored)
    if sites and all(verdict == RED for verdict in s1):
        return Outcome(rel, "killed_s1", detail, restored)
    return Outcome(rel, "survivor", detail, restored)


# --- baseline and judgement ------------------------------------------------


def load_baseline(path):
    declared, survivors, excluded, problems = None, [], {}, []
    if not os.path.isfile(path):
        return Baseline(None, [], {}, [f"baseline ausente: {BASELINE_REL}"])
    for number, raw in enumerate(read_bytes(path).decode("utf-8").splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split(None, 2)
        if parts[0] == "SURVIVOR_COUNT" and len(parts) == 2 and parts[1].isdigit():
            declared = int(parts[1])
        elif parts[0] == "SURVIVOR" and len(parts) == 2:
            survivors.append(parts[1])
        elif parts[0] == "EXCLUDED" and len(parts) == 3:
            excluded[parts[1]] = parts[2]
        else:
            problems.append(f"{BASELINE_REL}:{number}: linha invalida: {line}")
    return Baseline(declared, survivors, excluded, problems)


def judge(outcomes, baseline):
    problems = list(baseline.problems)
    if not outcomes:
        problems.append("universo vazio: nenhum tests/tools/*.py com --selftest registrado (GL-40)")
    elif not any(o.state in PROVEN_STATES for o in outcomes.values()):
        problems.append("nenhum portao provado (piso zero, GL-40)")
    for o in outcomes.values():
        if not o.restored:
            problems.append(f"arquivo nao restaurado apos a sabotagem: {o.rel}")
    for rel in sorted(o.rel for o in outcomes.values() if o.state == "survivor"):
        if rel not in baseline.survivors:
            problems.append(f"sobrevive a sabotagem do codigo de saida e nao esta no baseline: {rel}")
    for rel in baseline.survivors:
        o = outcomes.get(rel)
        if o is None:
            problems.append(f"baseline obsoleto: {rel} nao e mais portao registrado; tire a linha")
        elif o.state != "survivor":
            problems.append(f"baseline obsoleto: {rel} ja nao sobrevive (estado {o.state}); tire a linha")
    for rel in baseline.excluded:
        if rel not in outcomes:
            problems.append(f"exclusao obsoleta: {rel} nao e mais portao registrado; tire a linha")
    if baseline.declared is None:
        problems.append("baseline sem linha SURVIVOR_COUNT")
    elif len(baseline.survivors) > baseline.declared:
        problems.append(f"baseline cresceu: {len(baseline.survivors)} entradas acima da contagem "
                        f"declarada {baseline.declared}")
    elif len(baseline.survivors) < baseline.declared:
        problems.append(f"contagem declarada {baseline.declared} diverge de {len(baseline.survivors)} "
                        f"entradas; atualize na mesma PR de limpeza")
    return problems


def run_check(root):
    if not os.path.isfile(os.path.join(root, CMAKE_REL)):
        print(f"FALHOU: sem {CMAKE_REL} em {root}")
        return 1
    files = git_tracked(root)
    if files is None:
        print(f"FALHOU: {root} nao e um repositorio git")
        return 1
    baseline = load_baseline(os.path.join(root, BASELINE_REL))
    with tempfile.TemporaryDirectory(prefix="exitsab-arena-") as arena:
        for rel in files:
            destination = os.path.join(arena, rel)
            os.makedirs(os.path.dirname(destination), exist_ok=True)
            shutil.copy2(os.path.join(root, rel), destination)
        subprocess.run(["git", "init", "-q", arena], check=True)
        # update-index, not add: add refuses paths that a copied .gitignore covers.
        subprocess.run(["git", "-C", arena, "update-index", "--add", "-z", "--stdin"], check=True,
                       input=b"\0".join(item.encode("utf-8", "surrogateescape") for item in files) + b"\0")
        cmake_text = read_bytes(os.path.join(arena, CMAKE_REL)).decode("utf-8")
        blocks = orphan.extract_add_test_blocks(cmake_text)
        universe, unregistered = {}, []
        for rel in tracked_tools(files):
            registration = find_registration(blocks, cmake_text, rel, arena)
            if registration is None:
                unregistered.append(rel)
            else:
                universe[rel] = registration
        outcomes = {}
        for rel in sorted(universe):
            if rel in baseline.excluded:
                outcomes[rel] = Outcome(rel, "excluded", baseline.excluded[rel], True)
            else:
                outcomes[rel] = sweep_gate(arena, rel, universe[rel])
    counts = Counter(o.state for o in outcomes.values())
    print(f"{SCRIPT_NAME}: universo {len(outcomes)}; sobreviventes {counts['survivor']}, "
          f"mortos por S2 {counts['killed_s2']}, mortos por S1 {counts['killed_s1']}, "
          f"não provados {counts['unproven']}, excluídos {counts['excluded']}; "
          f"sem registro de --selftest: {len(unregistered)}")
    for o in sorted(outcomes.values(), key=lambda item: item.rel):
        if o.state in ("survivor", "unproven", "excluded"):
            print(f"{o.state.upper()} {o.rel} ({o.detail})")
    problems = judge(outcomes, baseline)
    for problem in problems:
        print(f"FALHOU: {problem}")
    if problems:
        return 1
    print(f"{SCRIPT_NAME}: ok")
    return 0


# --- --selftest: fake repositories with planted gates ----------------------


def registration_block(name):
    return (f"add_test(\n    NAME {name}_selftest\n    COMMAND \"${{GLINTFX_PYTHON3_EXECUTABLE}}\"\n"
            f"        \"${{CMAKE_CURRENT_SOURCE_DIR}}/tools/{name}.py\" --selftest\n)\n"
            f"set_tests_properties({name}_selftest PROPERTIES\n    LABELS selftest\n"
            f"    FAIL_REGULAR_EXPRESSION \"FALHOU\")\n")


def make_fake_repo(root, gate_names, baseline_text):
    os.makedirs(os.path.join(root, "tests", "tools"))
    blocks = []
    for name in gate_names:
        write_bytes(os.path.join(root, TOOLS_REL, name + ".py"), GATE_SOURCES[name].encode("utf-8"))
        blocks.append(registration_block(name))
    write_bytes(os.path.join(root, CMAKE_REL), "\n".join(blocks).encode("utf-8") or b"\n")
    write_bytes(os.path.join(root, BASELINE_REL), baseline_text.encode("utf-8"))
    subprocess.run(["git", "init", "-q", root], check=True)
    subprocess.run(["git", "-C", root, "add", "--", "tests"], check=True)


SURVIVES = "gate_survives"
CASES = [
    # (label, gates, baseline, expected rc, text that must appear in the output)
    ("boa: sobrevivente no baseline, vermelho e nao provado contados",
     ["gate_kills", SURVIVES, "gate_s1", "gate_red"],
     "# cabecalho\n\n  # comentario indentado\nSURVIVOR_COUNT 1\nSURVIVOR tests/tools/gate_survives.py\n",
     0, "não provados 1"),
    ("sobrevivente novo fora do baseline reprova",
     ["gate_kills", SURVIVES, "gate_s1", "gate_red"],
     "SURVIVOR_COUNT 0\n",
     1, "sobrevive a sabotagem do codigo de saida e nao esta no baseline: tests/tools/gate_survives.py"),
    ("baseline obsoleto: portao listado que ja morre reprova",
     ["gate_kills", SURVIVES, "gate_s1", "gate_red"],
     "SURVIVOR_COUNT 2\nSURVIVOR tests/tools/gate_survives.py\nSURVIVOR tests/tools/gate_kills.py\n",
     1, "baseline obsoleto: tests/tools/gate_kills.py"),
    ("baseline cresceu sem a contagem declarada acompanhar reprova",
     [SURVIVES],
     "SURVIVOR_COUNT 0\nSURVIVOR tests/tools/gate_survives.py\n",
     1, "baseline cresceu: 1 entradas acima da contagem declarada 0"),
    ("universo vazio reprova",
     [],
     "SURVIVOR_COUNT 0\n",
     1, "universo vazio"),
    ("nenhum portao provado (so base vermelha) reprova",
     ["gate_red"],
     "SURVIVOR_COUNT 0\n",
     1, "nenhum portao provado"),
    ("exclusao obsoleta (nome que nao e portao) reprova",
     [SURVIVES],
     "SURVIVOR_COUNT 1\nSURVIVOR tests/tools/gate_survives.py\n"
     "EXCLUDED tests/tools/gate_sumiu.py conteiner\n",
     1, "exclusao obsoleta: tests/tools/gate_sumiu.py"),
    ("portao excluido nao roda e passa",
     [SURVIVES, "gate_kills"],
     "SURVIVOR_COUNT 1\nSURVIVOR tests/tools/gate_survives.py\n"
     "EXCLUDED tests/tools/gate_kills.py conteiner\n",
     0, "excluídos 1"),
    ("baseline sem linha de contagem reprova",
     [SURVIVES],
     "SURVIVOR tests/tools/gate_survives.py\n",
     1, "baseline sem linha SURVIVOR_COUNT"),
    ("portao que morre so por S2 conta como morto por S2 (sem sitio constante)",
     ["gate_s2only"],
     "SURVIVOR_COUNT 0\n",
     0, "sobreviventes 0, mortos por S2 1, mortos por S1 0"),
    ("portao vermelho so por FAIL_REGULAR_EXPRESSION (rc 0) conta como morto por S2",
     ["gate_regex"],
     "SURVIVOR_COUNT 0\n",
     0, "sobreviventes 0, mortos por S2 1, mortos por S1 0"),
    ("o prologo nao entra no --selftest: portao com filho em selftest sobrevive",
     ["gate_prologo"],
     "SURVIVOR_COUNT 1\nSURVIVOR tests/tools/gate_prologo.py\n",
     0, "sobreviventes 1, mortos por S2 0, mortos por S1 0"),
    ("contagem declarada maior que as entradas reprova (ramo de contagem menor)",
     [SURVIVES, "gate_prologo"],
     "SURVIVOR_COUNT 3\nSURVIVOR tests/tools/gate_survives.py\nSURVIVOR tests/tools/gate_prologo.py\n",
     1, "contagem declarada 3 diverge de 2 entradas"),
    ("contagem declarada menor que as entradas reprova pelo ramo de crescimento",
     [SURVIVES, "gate_prologo"],
     "SURVIVOR_COUNT 1\nSURVIVOR tests/tools/gate_survives.py\nSURVIVOR tests/tools/gate_prologo.py\n",
     1, "baseline cresceu: 2 entradas acima da contagem declarada 1"),
    ("baseline lista portao que nao existe mais reprova como obsoleto",
     [SURVIVES],
     "SURVIVOR_COUNT 2\nSURVIVOR tests/tools/gate_survives.py\nSURVIVOR tests/tools/gate_sumiu.py\n",
     1, "baseline obsoleto: tests/tools/gate_sumiu.py nao e mais portao registrado"),
    ("contagem malformada reprova como linha invalida",
     [SURVIVES],
     "SURVIVOR_COUNT abc\nSURVIVOR tests/tools/gate_survives.py\n",
     1, "linha invalida: SURVIVOR_COUNT abc"),
    ("linha SURVIVOR com token sobrando reprova como linha invalida",
     [SURVIVES],
     "SURVIVOR_COUNT 1\nSURVIVOR tests/tools/gate_survives.py extra\n",
     1, "linha invalida: SURVIVOR tests/tools/gate_survives.py extra"),
    ("linha EXCLUDED sem motivo reprova como linha invalida",
     [SURVIVES],
     "SURVIVOR_COUNT 1\nSURVIVOR tests/tools/gate_survives.py\nEXCLUDED tests/tools/gate_kills.py\n",
     1, "linha invalida: EXCLUDED tests/tools/gate_kills.py"),
    ("portao excluido aparece no relatorio com o motivo",
     [SURVIVES, "gate_kills"],
     "SURVIVOR_COUNT 1\nSURVIVOR tests/tools/gate_survives.py\nEXCLUDED tests/tools/gate_kills.py conteiner\n",
     0, "EXCLUDED tests/tools/gate_kills.py (conteiner)"),
    ("so sobreviventes, sem morto, passa como portao provado",
     [SURVIVES],
     "SURVIVOR_COUNT 1\nSURVIVOR tests/tools/gate_survives.py\n",
     0, "sobreviventes 1, mortos por S2 0, mortos por S1 0"),
]


def selftest_main():
    with tempfile.TemporaryDirectory(prefix="exitsab-selftest-") as tmp:
        for index, (label, gates, baseline_text, expected_rc, expected_text) in enumerate(CASES):
            root = os.path.join(tmp, f"caso{index}")
            make_fake_repo(root, gates, baseline_text)
            buffer = io.StringIO()
            with contextlib.redirect_stdout(buffer):
                rc = run_check(root)
            output = buffer.getvalue()
            if rc != expected_rc or expected_text not in output:
                print(f"FALHOU caso {index} ({label}): rc {rc}, esperado {expected_rc}, "
                      f"texto '{expected_text}'\n{output}")
                return 1
    if not selftest_cli_child():
        return 1
    print(f"selftest: {len(CASES) + 1} controles OK")
    return 0


def selftest_cli_child():
    # The real command line runs in a child process, so a sabotaged copy of this file
    # (exit forced to 0 outside --selftest) is seen through its exit code.
    with tempfile.TemporaryDirectory(prefix="exitsab-cli-") as tmp:
        root = os.path.join(tmp, "vazio")
        make_fake_repo(root, [], "SURVIVOR_COUNT 0\n")
        run = subprocess.run([sys.executable, os.path.abspath(__file__), "--check", root],
                             capture_output=True, text=True, check=False)
    if run.returncode != 1 or "universo vazio" not in run.stdout:
        print(f"FALHOU caso CLI (--check em processo filho): rc {run.returncode}, esperado 1 "
              f"com 'universo vazio'\n{run.stdout}{run.stderr}")
        return False
    return True


def main(argv):
    if argv == ["--selftest"]:
        return selftest_main()
    if len(argv) == 2 and argv[0] == "--check":
        return run_check(os.path.abspath(argv[1]))
    print(f"uso: {SCRIPT_NAME} --check <raiz> | --selftest", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
