#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_no_x11.py - CI gate for GODS_LAWS.md GL-05 (Linux e Wayland
# puro, sem X11) e GL-06 (parser de keymap proprio; libxkbcommon fora).
#
# PORT of the former tests/tools/check_no_x11.sh (POSIX sh), retired
# in the same fatia that wrote this file (GATE-TREE-PARITY, GODS_LAWS.md
# GL-04, decisao do lider: "O comportamento deve ser igual em qualquer
# OS" - the sh version was if(UNIX)-guarded in tests/CMakeLists.txt,
# so nothing checked X11/libxkbcommon-forbidden terms on the Windows
# CI job at all, even though every term this gate looks for is plain
# text with no Unix-specific mechanism behind the check itself).
# Registered here, unguarded, as an ordinary ctest case - the same
# shape check_layers.py and check_vendor_purity.py already proved
# works on all five platforms.
#
# The sh version's own header documented three GODS_LAWS.md GL-40
# achados against the block it replaced (inline in the "leis" job of
# .github/workflows/ci.yml at the time): empty scan passed silently,
# tools/ and .github/ were never swept, and the forbidden-term list was
# shorter than the law. This port carries all three fixes forward -
# see require_nonempty_scan(), code_dirs() and FORBIDDEN_NEEDLES below.
#
# GATE-TREE-PARITY-NEWLINE (closed here BY CONSTRUCTION, same class
# check_layers.py/check_vendor_purity.py's own headers document): the
# sh version's `find ... | while IFS= read -r f` is a newline-joined
# shell listing a hostile filename could split. os.walk() below reads
# directory entries directly from the filesystem as discrete Python
# strings, one per entry - there is no text stream to split.
#
# AUTOEXCLUSAO, explicita e estreita (nao um buraco): este PROPRIO
# arquivo precisa conter, em texto puro, cada termo que ele proibe -
# sem isso nao ha o que varrer contra. Ele se auto-acusaria se fosse
# incluido na propria varredura. A exclusao e do CAMINHO EXATO deste
# arquivo (SELF_PATH_SUFFIX abaixo), nunca de um diretorio, nunca de
# outro arquivo - ver selftest_self_exclusion_control.
#
# EXCECAO DE CAMINHO EXATO, decisao do lider D-WP1-0011 (28/11/2026, sob a GL-05): o lock Fedora da onda,
# tools/ci/env/lock/fedora.versionlock.toml, e a segunda e ultima excecao. Ele traz libxkbcommon porque e o fecho de
# dependencias do KWin de teste; o lock so fixa a versao e nada entra na biblioteca. Nenhuma outra exclusao: nao e
# por diretorio, por extensao nem por glob - ver selftest_lock_exclusion_control.
#
# Usage:
#   check_no_x11.py <repo-root-directory>
#   check_no_x11.py --selftest
#
# --selftest roda sete controles (positivo, negativo, varredura
# vazia, autoexclusao estreita, excecao de caminho do lock, cache do arquivo isento e cache negativo)
# contra fixtures descartaveis sob tempfile.mkdtemp, nunca contra a arvore rastreada real.
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import os
import re
import shutil
import sys
import tempfile

SCRIPT_NAME = "check_no_x11.py"

# Caminho deste arquivo relativo a raiz do repo, em forma POSIX ('/'),
# usado tanto no modo real quanto nas fixtures do --selftest.
SELF_PATH_SUFFIX = "tests/tools/check_no_x11.py"

# Excecao de CAMINHO EXATO, decisao do lider D-WP1-0011 (28/11/2026), sob a GL-05: o lock Fedora da onda traz
# libxkbcommon e libxkbcommon-x11 porque sao o fecho de dependencias do KWin de teste. O compositor ja os
# instalava; o lock so fixa a versao, e nada entra na biblioteca (GL-06 segue valendo). Nao e por diretorio, nao
# e por extensao, nao e por glob: so este arquivo, e so neste caminho. O selftest prova o irmao e o homonimo.
LOCK_PATH_SUFFIX = "tools/ci/env/lock/fedora.versionlock.toml"

# As duas unicas excecoes, ambas de caminho exato e comparadas por igualdade (nunca por prefixo, glob ou extensao).
EXACT_PATH_EXCLUSIONS = (SELF_PATH_SUFFIX, LOCK_PATH_SUFFIX)

# Termos proibidos pela GL-05 (Wayland puro, sem X11) e GL-06 (parser de
# keymap proprio, libxkbcommon fora) - ver o cabecalho acima para a
# origem de cada um. Fechado por construcao (GODS_LAWS.md GL-40 item 5),
# nao ampliado por busca dirigida.
FORBIDDEN_NEEDLES = (
    r"Xlib\.h",
    r"xcb/",
    r"XOpenDisplay",
    r"XTestFake",
    r"xkbcommon",
    r"XWayland",
    r"Xvfb",
    r"xvfb-run",
    r"xdotool",
    r"X11/",
)

_FORBIDDEN_PATTERN = re.compile("|".join(FORBIDDEN_NEEDLES))

_CODE_DIR_CANDIDATES = ("src", "include", "tests", "examples", "demos", "cmake", "tools", ".github")


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- enumeracao ------------------------------------------------------

# PORTAO-X11-SE-ACUSA-PELO-CACHE: the exempt Python source also has a bytecode cache,
# written by any local import of it, and that cache carries the forbidden terms as
# constants. Only the cache derived from an exempt source is exempt, at its exact
# __pycache__ path (any interpreter tag); a cache of any other module, or the same
# name in another directory, stays under the scan.
EXEMPT_PYTHON_SOURCES = (SELF_PATH_SUFFIX,)


def is_bytecode_cache_of_exempt_source(rel_path):
    for source in EXEMPT_PYTHON_SOURCES:
        directory, _, base = source.rpartition("/")
        stem = base[: -len(".py")]
        prefix = f"{directory}/__pycache__/{stem}."
        tag = rel_path[len(prefix):-len(".pyc")] if rel_path.startswith(prefix) else ""
        if tag and rel_path.endswith(".pyc") and "/" not in tag:
            return True
    return False



def code_dirs(root):
    for candidate in _CODE_DIR_CANDIDATES:
        path = os.path.join(root, candidate)
        if os.path.isdir(path):
            yield path


def scanned_files(root):
    """One os.walk() per candidate directory, with the self-excluded
    path removed at the single point that enumerates file by file -
    before any pattern search, mirroring the sh version's own
    scanned_files() ordering.
    """
    files = []
    for source_dir in code_dirs(root):
        for dirpath, _dirnames, filenames in os.walk(source_dir):
            for name in filenames:
                full_path = os.path.join(dirpath, name)
                rel_path = os.path.relpath(full_path, root).replace(os.sep, "/")
                if rel_path in EXACT_PATH_EXCLUSIONS or is_bytecode_cache_of_exempt_source(rel_path):
                    continue
                files.append(full_path)
    return files


def violations_in_file(path):
    violations = []
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as handle:
            for lineno, line in enumerate(handle, start=1):
                if _FORBIDDEN_PATTERN.search(line):
                    violations.append((path, lineno))
    except OSError as exc:
        print(f"{SCRIPT_NAME}: {path}: open refused ({exc})", file=sys.stderr)
    return violations


# GODS_LAWS.md GL-40 (piso de varredura nao-vazia): zero files found
# under any of the code dirs is not "nothing to report", and reproves -
# the exact achado (a) the sh version's own header names.
def require_nonempty_scan(file_count):
    if file_count == 0:
        print(f"{SCRIPT_NAME}: varredura vazia (0 arquivos)", file=sys.stderr)
        return False
    return True


# --- checagem ----------------------------------------------------------


def check_no_x11(root):
    files = scanned_files(root)
    file_count = len(files)

    if not require_nonempty_scan(file_count):
        return False

    violations = []
    for f in files:
        violations.extend(violations_in_file(f))

    if violations:
        print(
            f"{SCRIPT_NAME}: PROIBIDO (GODS_LAWS.md GL-05 Wayland puro, GL-06 keymap proprio):",
            file=sys.stderr,
        )
        for path, lineno in violations:
            print(f"{path}:{lineno}", file=sys.stderr)
        return False

    print(f"{SCRIPT_NAME}: 0 ocorrencia(s) em {file_count} arquivo(s) varrido(s)")
    return True


# --- real mode -------------------------------------------------------


def real_main(args):
    if len(args) != 1:
        fail("usage: check_no_x11.py <repo-root-directory>")
    root = args[0]
    if not os.path.isdir(root):
        fail(f"directory not found: {root}")
    if not check_no_x11(root):
        fail("X11 ou libxkbcommon proibidos encontrados (ver mensagem acima)")


# --- fixtures and controls for --selftest -----------------------------


def make_scratch_workdir():
    # A hand written Unix path does not exist on every platform (Windows
    # has no /tmp). dir=os.environ.get("TMPDIR") without a hardcoded
    # fallback lets tempfile.mkdtemp fall through to gettempdir(), which
    # already checks TMPDIR/TEMP/TMP and then the platform default.
    return tempfile.mkdtemp(prefix="glintfx-no-x11-selftest-", dir=os.environ.get("TMPDIR"))


def make_clean_fixture(root):
    src_dir = os.path.join(root, "src")
    os.makedirs(src_dir, exist_ok=True)
    with open(os.path.join(src_dir, "janela.cpp"), "w", encoding="utf-8") as handle:
        handle.write("// codigo limpo, sem termo proibido\n")


def _make_capture():
    import contextlib
    import io

    class _Captured:
        __slots__ = ("result", "text")

        def __init__(self, result, text):
            self.result = result
            self.text = text

    def capture(fn):
        buffer = io.StringIO()
        with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
            result = fn()
        return _Captured(result, buffer.getvalue())

    return capture


# Positive control: clean fixture. Expected: passes.
def selftest_positive_control(scratch, capture):
    root = os.path.join(scratch, "positive")
    make_clean_fixture(root)

    outcome = capture(lambda: check_no_x11(root))
    if outcome.result:
        print("selftest: controle POSITIVO OK (fixture limpa aprovada)")
        return True
    print(
        "selftest: controle POSITIVO FALHOU (fixture limpa deveria ter sido aprovada)",
        file=sys.stderr,
    )
    print(outcome.text, file=sys.stderr)
    return False


# Negative control: plants EVERY forbidden term in tools/ AND in
# .github/ (the two directories the sh version's own achado (b) never
# swept). Expected: each term, in each new directory, reproves and is
# cited in the message.
def selftest_negative_control(scratch, capture):
    root = os.path.join(scratch, "negative")
    make_clean_fixture(root)
    tools_dir = os.path.join(root, "tools", "ci")
    github_dir = os.path.join(root, ".github", "workflows")
    os.makedirs(tools_dir, exist_ok=True)
    os.makedirs(github_dir, exist_ok=True)

    ok = True
    termos = ("Xlib.h", "xcb/foo", "XOpenDisplay", "XTestFakeKeyEvent", "xkbcommon",
              "XWayland", "Xvfb", "xvfb-run", "xdotool", "X11/Xutil.h")
    for termo in termos:
        slug = re.sub(r"[^a-zA-Z0-9]", "_", termo)
        alvo = os.path.join(tools_dir, f"plantado_{slug}.sh")
        with open(alvo, "w", encoding="utf-8") as handle:
            handle.write(f"# {termo}\n")

        outcome = capture(lambda alvo=alvo: check_no_x11(root))
        if outcome.result:
            print(f"selftest: controle NEGATIVO FALHOU (termo '{termo}' em tools/ nao foi pego)", file=sys.stderr)
            ok = False
        elif alvo not in outcome.text:
            print(f"selftest: controle NEGATIVO FALHOU (reprovou, mas nao citou {alvo})", file=sys.stderr)
            print(outcome.text, file=sys.stderr)
            ok = False
        os.remove(alvo)

    alvo = os.path.join(github_dir, "plantado.yml")
    with open(alvo, "w", encoding="utf-8") as handle:
        handle.write("run: xvfb-run ./demo\n")
    outcome = capture(lambda: check_no_x11(root))
    if outcome.result:
        print("selftest: controle NEGATIVO FALHOU (termo em .github/ nao foi pego)", file=sys.stderr)
        ok = False
    elif alvo not in outcome.text:
        print(f"selftest: controle NEGATIVO FALHOU (reprovou, mas nao citou {alvo})", file=sys.stderr)
        print(outcome.text, file=sys.stderr)
        ok = False
    os.remove(alvo)

    if ok:
        print("selftest: controle NEGATIVO OK (dez termos, tools/ e .github/, todos pegos e citados)")
    return ok


# Empty-scan floor: none of the swept directories exist. Expected:
# reproves with "varredura vazia" in the message.
def selftest_empty_scan_control(scratch, capture):
    root = os.path.join(scratch, "empty")
    os.makedirs(root, exist_ok=True)

    outcome = capture(lambda: check_no_x11(root))
    if outcome.result:
        print(
            "selftest: controle de VARREDURA VAZIA FALHOU (deveria recusar raiz sem diretorio de codigo, mas passou)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "varredura vazia" not in outcome.text:
        print(
            "selftest: controle de VARREDURA VAZIA FALHOU (recusou, mas nao disse 'varredura vazia')",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle de VARREDURA VAZIA OK (raiz sem diretorio de codigo recusada)")
    return True


# Narrow self-exclusion control: plants a forbidden term inside the
# self-excluded file itself (must PASS, else this gate would accuse
# itself every real run) AND, in the SAME directory, inside a SIBLING
# file (must REPROVE - proof the exclusion is of one file, not the
# whole tests/tools/ directory).
def selftest_self_exclusion_control(scratch, capture):
    root = os.path.join(scratch, "self_exclusion")
    make_clean_fixture(root)
    self_dir = os.path.join(root, "tests", "tools")
    os.makedirs(self_dir, exist_ok=True)

    self_file = os.path.join(self_dir, "check_no_x11.py")
    with open(self_file, "w", encoding="utf-8") as handle:
        handle.write("# contem Xvfb de proposito, e o alvo da autoexclusao\n")

    outcome = capture(lambda: check_no_x11(root))
    if not outcome.result:
        print(
            "selftest: controle de AUTOEXCLUSAO FALHOU (o proprio arquivo excluido foi pego - "
            "o gate se acusaria sozinho em producao)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        os.remove(self_file)
        return False

    alvo = os.path.join(self_dir, "outro_arquivo.sh")
    with open(alvo, "w", encoding="utf-8") as handle:
        handle.write("# xdotool plantado no irmao, nao no arquivo excluido\n")

    outcome = capture(lambda: check_no_x11(root))
    if outcome.result:
        print(
            "selftest: controle de AUTOEXCLUSAO FALHOU (irmao no mesmo diretorio do arquivo excluido escapou - "
            "a exclusao vazou para o diretorio inteiro)",
            file=sys.stderr,
        )
        os.remove(self_file)
        os.remove(alvo)
        return False
    if alvo not in outcome.text:
        print(
            "selftest: controle de AUTOEXCLUSAO FALHOU (reprovou o irmao, mas nao o citou na mensagem)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        os.remove(self_file)
        os.remove(alvo)
        return False

    os.remove(self_file)
    os.remove(alvo)
    print("selftest: controle de AUTOEXCLUSAO OK (arquivo excluido passa, irmao no mesmo diretorio reprova)")
    return True


# Exception of the exact path LOCK_PATH_SUFFIX (D-WP1-0011): the term inside the excluded lock PASSES; the same term
# in a SIBLING of the same directory REPROVES and is cited; the same file name under the OLD path (tools/ci/lock/)
# REPROVES too, which proves the exclusion is by full path and not by base name.
def selftest_lock_exclusion_control(scratch, capture):
    root = os.path.join(scratch, "lock_exclusion")
    make_clean_fixture(root)
    lock_dir = os.path.join(root, "tools", "ci", "env", "lock")
    os.makedirs(lock_dir, exist_ok=True)
    lock_file = os.path.join(lock_dir, "fedora.versionlock.toml")
    with open(lock_file, "w", encoding="utf-8") as handle:
        handle.write('[[packages]]\nname = "libxkbcommon"\n')

    outcome = capture(lambda: check_no_x11(root))
    if not outcome.result:
        print(
            "selftest: controle de EXCECAO DE LOCK FALHOU (o termo dentro do lock excluido foi pego - "
            "o gate reprovaria o lock da onda)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False

    irmao = os.path.join(lock_dir, "outro.toml")
    with open(irmao, "w", encoding="utf-8") as handle:
        handle.write('name = "libxkbcommon"\n')
    outcome = capture(lambda: check_no_x11(root))
    os.remove(irmao)
    if outcome.result or irmao not in outcome.text:
        print(
            "selftest: controle de EXCECAO DE LOCK FALHOU (o irmao no mesmo diretorio do lock escapou "
            "ou nao foi citado - a excecao vazou para o diretorio)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False

    homonimo_dir = os.path.join(root, "tools", "ci", "lock")
    os.makedirs(homonimo_dir, exist_ok=True)
    homonimo = os.path.join(homonimo_dir, "fedora.versionlock.toml")
    with open(homonimo, "w", encoding="utf-8") as handle:
        handle.write('name = "libxkbcommon"\n')
    outcome = capture(lambda: check_no_x11(root))
    os.remove(homonimo)
    if outcome.result or homonimo not in outcome.text:
        print(
            "selftest: controle de EXCECAO DE LOCK FALHOU (o homonimo no caminho antigo escapou - "
            "a excecao vazou pelo nome do arquivo, nao pelo caminho)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False

    print(
        "selftest: controle de EXCECAO DE LOCK OK (lock excluido passa; irmao e homonimo no caminho antigo reprovam e sao citados)"
    )
    return True


# Cache control (PORTAO-X11-SE-ACUSA-PELO-CACHE): the bytecode cache of the exempt file,
# planted at its exact __pycache__ path with the running interpreter's tag, must PASS.
# Without this exemption, a cache left by a previous local run carries the forbidden
# terms as constants and the gate reproves the file it exempts.
def selftest_self_cache_exclusion_control(scratch, capture):
    root = os.path.join(scratch, "self_cache")
    make_clean_fixture(root)
    cache_dir = os.path.join(root, "tests", "tools", "__pycache__")
    os.makedirs(cache_dir, exist_ok=True)
    cache_file = os.path.join(cache_dir, f"check_no_x11.{sys.implementation.cache_tag}.pyc")
    with open(cache_file, "w", encoding="utf-8") as handle:
        handle.write("xdotool XOpenDisplay (constantes do proprio arquivo isento)\n")

    outcome = capture(lambda: check_no_x11(root))
    if not outcome.result:
        print(
            "selftest: controle de CACHE DO ARQUIVO ISENTO FALHOU (o .pyc derivado do proprio arquivo "
            "isento foi pego - resíduo de execucao local reprova o gate)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle de CACHE DO ARQUIVO ISENTO OK (.pyc derivado do arquivo isento passa)")
    return True


# Cache negative control: a planted cache with the forbidden term must REPROVE and be cited when it is
# the cache of a NON-exempt module in the same __pycache__, or the exempt name in a different directory.
def selftest_cache_negative_control(scratch, capture):
    root = os.path.join(scratch, "cache_negative")
    make_clean_fixture(root)
    tag = sys.implementation.cache_tag
    plants = (
        os.path.join(root, "tests", "tools", "__pycache__", f"outro_modulo.{tag}.pyc"),
        os.path.join(root, "tests", "__pycache__", f"check_no_x11.{tag}.pyc"),
    )
    ok = True
    for alvo in plants:
        os.makedirs(os.path.dirname(alvo), exist_ok=True)
        with open(alvo, "w", encoding="utf-8") as handle:
            handle.write("xdotool plantado no cache de modulo nao isento\n")
        outcome = capture(lambda alvo=alvo: check_no_x11(root))
        if outcome.result:
            print(f"selftest: controle de CACHE NEGATIVO FALHOU (cache {alvo} escapou da varredura)", file=sys.stderr)
            ok = False
        elif alvo not in outcome.text:
            print(f"selftest: controle de CACHE NEGATIVO FALHOU (reprovou, mas nao citou {alvo})", file=sys.stderr)
            print(outcome.text, file=sys.stderr)
            ok = False
        os.remove(alvo)
    if ok:
        print("selftest: controle de CACHE NEGATIVO OK (cache de modulo nao isento e de outro diretorio reprovam e sao citados)")
    return ok


def selftest_main():
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    scratch = make_scratch_workdir()
    capture = _make_capture()
    try:
        controls = [
            selftest_positive_control(scratch, capture),
            selftest_negative_control(scratch, capture),
            selftest_empty_scan_control(scratch, capture),
            selftest_self_exclusion_control(scratch, capture),
            selftest_lock_exclusion_control(scratch, capture),
            selftest_self_cache_exclusion_control(scratch, capture),
            selftest_cache_negative_control(scratch, capture),
        ]
        if not all(controls):
            print("check_no_x11.py --selftest: FALHOU (ver acima)", file=sys.stderr)
            sys.exit(1)
        print(f"check_no_x11.py --selftest: os {len(controls)} controles OK")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


# Set to True by the selftest entry right after the entry-guard control below
# passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_no_x11.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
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
        ("não rodou", ["check_no_x11.py", "--selftest"], False, 1,
         "check_no_x11.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["check_no_x11.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_no_x11.py"], False, None, ""),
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
