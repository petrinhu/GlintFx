#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_self_registration_pinned.py - FACADE-PIN, G2 (docs/plano-
# conserto-fachadas-uaf.md sec. 9, GODS_LAWS.md GL-19/L-36/GL-40): the
# portao that covers what G1 (the pinned_adapter<A> concept, platform/
# port/adapter_pin.hpp) structurally CANNOT reach - a class that
# registers its own address with the operating system but is never
# selected through display_connection_port/window_adapter_port/
# gl_context_adapter_port in the first place. wayland_shell_adapter and
# wayland_seat_adapter (this plan's own varredura #2/#3) are exactly
# that: xdg_wm_base_add_listener()/wl_seat_add_listener() take `this`,
# but neither class is ever named in a `requires display_connection_
# port<A>` clause, so G1's compile-time check never even looks at them.
#
# THE RULE: any class whose OWN .cpp file contains one of the four
# self-registration needles below (_add_listener(, CreateWindowExW with
# `this` as the lpParam, GWLP_USERDATA, lpParam) must have, in its own
# .hpp file, BOTH deleted move special members - `ClassName(ClassName
# &&) = delete;` and `ClassName &operator=(ClassName &&) = delete;`,
# literally, the exact shape every adapter in this fatia was edited to
# have. A class that registers `this` and still compiles a move
# constructor is the THIRD ENCARNACAO this plan's own sec. 6 table
# warns about - a future adapter that forgets D-UAF-1 reproves here,
# lexically, even if it never touches a port concept at all.
#
# LEXICAL, NOT A C++ PARSER (same discipline check_layers.py/check_
# no_x11.py already use for this project's own gates): a needle found
# in a .cpp maps to the class declared in the SIBLING .hpp of the same
# base name - true for every file in src/platform/wayland/ and
# src/platform/win32/ today (one class per file, this project's own
# GL-17 atomization). A future file that breaks this one-class-per-file
# convention is exactly the kind of drift the adversarial reviewer
# checks for, not something this script tries to parse around.
#
# Usage:
#   check_self_registration_pinned.py <source-root-directory>
#   check_self_registration_pinned.py --selftest
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import os
import re
import shutil
import sys
import tempfile

SCRIPT_NAME = "check_self_registration_pinned.py"

# Three of the four self-registration needles this plan's own sec. 9
# names, verbatim - unambiguous by themselves in this project's own
# vocabulary. `CreateWindowExW(..., this)` is checked SEPARATELY below
# (_create_window_ex_w_registers_this): a bare "CreateWindowExW(" also
# matches a throwaway helper window with lpParam=nullptr (wgl_extension_
# loader.cpp's own dummy context window, which owns no state to
# register at all) - the needle this plan names is the CALL WITH
# `this`, not the mere presence of the function name.
_REGISTRATION_NEEDLES = (
    "_add_listener(",
    "GWLP_USERDATA",
    "lpParam",
)

# Matches CreateWindowExW(...) allowing ONE level of nested parens
# inside an argument (this project's own calls nest exactly one, e.g.
# ::GetModuleHandleW(nullptr)) - deliberately not a full C++ parser,
# same lexical-scan discipline this file's own header comment already
# names for check_layers.py/check_no_x11.py.
_CREATE_WINDOW_EX_W_CALL_PATTERN = re.compile(
    r"CreateWindowExW\(((?:[^()]|\([^()]*\))*)\)", re.DOTALL
)
_THIS_WORD_PATTERN = re.compile(r"\bthis\b")


def _create_window_ex_w_registers_this(code_text):
    for match in _CREATE_WINDOW_EX_W_CALL_PATTERN.finditer(code_text):
        if _THIS_WORD_PATTERN.search(match.group(1)):
            return True
    return False

_SCAN_SUBDIRS = (os.path.join("src", "platform", "wayland"), os.path.join("src", "platform", "win32"))

# Real declaration only, not a mention inside a comment ("the same
# class ... already gives" reads as "class now" to a naive \bclass\s+
# (\w+)\b - measured against this project's own header comments, which
# talk ABOUT a class constantly): requires `{` or `:` right after the
# name (a base-clause or the opening brace), which prose never has.
_CLASS_DECL_PATTERN = re.compile(r"\bclass\s+(\w+)\s*[:{]")

# Strips `//` line comments and `/* */` block comments before any
# regex runs against a file's own text - both class_name_in_header()
# and header_declares_pinned_moves() below need this, or a comment
# that happens to mention "class X" or paste a `= delete;` shape in
# prose (this file's own header comment does exactly that, describing
# what the fix looks like) would be read as real code.
_COMMENT_PATTERN = re.compile(r"//[^\n]*|/\*.*?\*/", re.DOTALL)


def _strip_comments(text):
    return _COMMENT_PATTERN.sub(" ", text)


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def _read_text(path):
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as handle:
            return handle.read()
    except OSError as exc:
        print(f"{SCRIPT_NAME}: {path}: open refused ({exc})", file=sys.stderr)
        return None


def cpp_files_with_registration_site(root):
    """Every .cpp under the two scanned subdirectories that contains at
    least one of the four needles OUTSIDE a comment - the SITES this
    gate exists to enumerate. Returns a list of (path, code_text) pairs,
    sorted, so the scan is deterministic across platforms (os.walk's
    own directory order is not guaranteed). `code_text` has comments
    already stripped, ready for every downstream check to reuse.
    """
    sites = []
    for rel_dir in _SCAN_SUBDIRS:
        abs_dir = os.path.join(root, rel_dir)
        if not os.path.isdir(abs_dir):
            continue
        for name in sorted(os.listdir(abs_dir)):
            if not name.endswith(".cpp"):
                continue
            path = os.path.join(abs_dir, name)
            text = _read_text(path)
            if text is None:
                continue
            code_text = _strip_comments(text)
            has_site = any(needle in code_text for needle in _REGISTRATION_NEEDLES)
            has_site = has_site or _create_window_ex_w_registers_this(code_text)
            if has_site:
                sites.append((path, code_text))
    return sites


def sibling_header_path(cpp_path):
    base, _ext = os.path.splitext(cpp_path)
    return base + ".hpp"


def class_name_in_header(header_code_text):
    match = _CLASS_DECL_PATTERN.search(header_code_text)
    return match.group(1) if match else None


def header_declares_pinned_moves(header_code_text, class_name):
    """Both deleted move special members, literally, the exact shape
    every adapter in this fatia was edited to have - see this file's
    own header comment for why a lexical match is enough here.
    """
    move_ctor_pattern = re.compile(
        rf"\b{re.escape(class_name)}\s*\(\s*{re.escape(class_name)}\s*&&\s*\)\s*=\s*delete\s*;"
    )
    move_assign_pattern = re.compile(
        rf"\boperator\s*=\s*\(\s*{re.escape(class_name)}\s*&&\s*\)\s*=\s*delete\s*;"
    )
    return bool(move_ctor_pattern.search(header_code_text)) and bool(
        move_assign_pattern.search(header_code_text)
    )


# The actual gate logic, factored out of real_main() so --selftest
# exercises the EXACT same function - not a reimplementation that could
# drift from production.
def check_self_registration_pinned(root):
    sites = cpp_files_with_registration_site(root)
    site_count = len(sites)

    # GODS_LAWS.md GL-40 (piso de varredura nao-vazia): zero sites found
    # is not "nothing to report" - it means the scan itself is broken
    # (wrong root, renamed subdirectory, needle list gone stale), and
    # this project has at least wayland_display_adapter.cpp/window_
    # adapter.cpp/shell_adapter.cpp registering `this` today.
    if site_count == 0:
        print(
            f"{SCRIPT_NAME}: varredura vazia (0 sitio(s) de registro encontrado(s) sob "
            f"{'/'.join(_SCAN_SUBDIRS)}) - GODS_LAWS.md GL-40",
            file=sys.stderr,
        )
        return False

    classes_checked = 0
    approved = 0
    failures = []

    for cpp_path, _cpp_code_text in sites:
        header_path = sibling_header_path(cpp_path)
        header_text = _read_text(header_path)
        if header_text is None:
            failures.append(f"{cpp_path}: sibling header not found or unreadable ({header_path})")
            continue
        header_code_text = _strip_comments(header_text)

        class_name = class_name_in_header(header_code_text)
        if class_name is None:
            failures.append(f"{header_path}: no \"class NAME\" declaration found")
            continue

        classes_checked += 1
        if header_declares_pinned_moves(header_code_text, class_name):
            approved += 1
        else:
            failures.append(
                f"{header_path}: class {class_name} registers `this` in {cpp_path} but does not "
                f"delete BOTH move special members ({class_name}(&&)=delete and "
                "operator=(&&)=delete) - GODS_LAWS.md GL-19/L-36 (FACADE-PIN, D-UAF-1)"
            )

    print(
        f"{SCRIPT_NAME}: sitios={site_count} classes={classes_checked} aprovadas={approved} "
        f"reprovadas={len(failures)}"
    )

    if failures:
        print(f"{SCRIPT_NAME}: reprovacoes:", file=sys.stderr)
        for line in failures:
            print(line, file=sys.stderr)
        return False

    return True


# --- real mode -------------------------------------------------------


def real_main(args):
    if len(args) != 1:
        fail("usage: check_self_registration_pinned.py <source-root-directory>")
    root = args[0]
    if not os.path.isdir(root):
        fail(f"directory not found: {root}")
    if not check_self_registration_pinned(root):
        fail("self-registration pin violation found (GODS_LAWS.md GL-19/L-36; see message above)")


# --- fixtures and controls for --selftest -----------------------------


def make_scratch_workdir():
    return tempfile.mkdtemp(
        prefix="glintfx-self-registration-pinned-selftest-", dir=os.environ.get("TMPDIR")
    )


def _write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)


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


_PINNED_HEADER_TEMPLATE = """// fixture
#pragma once
namespace glintfx::platform {{
class {name} {{
  public:
    {name}() noexcept = default;
    {name}(const {name} &) = delete;
    {name} &operator=(const {name} &) = delete;
    {name}({name} &&) = delete;
    {name} &operator=({name} &&) = delete;
}};
}} // namespace glintfx::platform
"""

_MOVABLE_HEADER_TEMPLATE = """// fixture
#pragma once
namespace glintfx::platform {{
class {name} {{
  public:
    {name}() noexcept = default;
    {name}(const {name} &) = delete;
    {name} &operator=(const {name} &) = delete;
    {name}({name} &&other) noexcept;
    {name} &operator=({name} &&other) noexcept;
}};
}} // namespace glintfx::platform
"""

_REGISTERING_CPP_TEMPLATE = """// fixture
#include "{name}.hpp"
namespace glintfx::platform {{
void register_it() {{
    wl_surface_add_listener(nullptr, nullptr, this);
}}
}} // namespace glintfx::platform
"""


# Positive control: a class that registers `this` AND deletes both move
# special members. Expected: passes, one class approved.
def selftest_positive_control(scratch, capture):
    root = os.path.join(scratch, "positive")
    _write(
        os.path.join(root, "src", "platform", "wayland", "pinned_thing.hpp"),
        _PINNED_HEADER_TEMPLATE.format(name="pinned_thing"),
    )
    _write(
        os.path.join(root, "src", "platform", "wayland", "pinned_thing.cpp"),
        _REGISTERING_CPP_TEMPLATE.format(name="pinned_thing"),
    )

    outcome = capture(lambda: check_self_registration_pinned(root))
    if outcome.result and "reprovadas=0" in outcome.text:
        print("selftest: controle POSITIVO OK (classe pinned aprovada)")
        return True
    print(
        "selftest: controle POSITIVO FALHOU (classe pinned deveria ter sido aprovada)",
        file=sys.stderr,
    )
    print(outcome.text, file=sys.stderr)
    return False


# Negative control: a class that registers `this` but is still movable.
# Expected: reproves and cites the header.
def selftest_negative_control(scratch, capture):
    root = os.path.join(scratch, "negative")
    header = os.path.join(root, "src", "platform", "wayland", "movable_thing.hpp")
    _write(header, _MOVABLE_HEADER_TEMPLATE.format(name="movable_thing"))
    _write(
        os.path.join(root, "src", "platform", "wayland", "movable_thing.cpp"),
        _REGISTERING_CPP_TEMPLATE.format(name="movable_thing"),
    )

    outcome = capture(lambda: check_self_registration_pinned(root))
    if outcome.result:
        print(
            "selftest: controle NEGATIVO FALHOU (classe movel que registra `this` deveria ter "
            "reprovado)",
            file=sys.stderr,
        )
        return False
    if header not in outcome.text:
        print(
            f"selftest: controle NEGATIVO FALHOU (reprovou, mas nao citou {header})",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle NEGATIVO OK (classe movel que registra `this` pega e citada)")
    return True


# Empty-scan floor: neither scanned subdirectory exists at all.
# Expected: reproves with "varredura vazia" in the message.
def selftest_empty_scan_control(scratch, capture):
    root = os.path.join(scratch, "empty")
    os.makedirs(root, exist_ok=True)

    outcome = capture(lambda: check_self_registration_pinned(root))
    if outcome.result:
        print(
            "selftest: controle de VARREDURA VAZIA FALHOU (raiz sem src/platform/wayland nem "
            "src/platform/win32 deveria ter sido recusada, mas passou)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "varredura vazia" not in outcome.text:
        print(
            "selftest: controle de VARREDURA VAZIA FALHOU (recusou, mas nao disse 'varredura "
            "vazia')",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle de VARREDURA VAZIA OK (raiz sem os subdiretorios recusada)")
    return True


# Verdict controls: the controls above check the bool and look for a word in
# the merged output. The ones below pin, as literals written by hand, the exact
# lines, the bool and the exit code of every path of
# check_self_registration_pinned() and real_main(), the needles, the header
# shapes, the dispatch of main(), the entry guard and the floor. The floor
# compares the NAMES of the controls actually run (recorded by control()) with
# the literal tuple below: a control removed, duplicated, added or replaced by
# a literal fails naming the control at fault.
# The gate's own message texts copied below ("sitio(s)", "reprovacoes") keep
# the gate's wording without accents on purpose: this change is scoped to the
# selftest. Every message the selftest writes itself is pt-br with accents.
SELFTEST_CONTROL_NAMES = (
    "POSITIVO",
    "NEGATIVO",
    "VARREDURA VAZIA",
    "AGULHAS",
    "CreateWindowExW COM this",
    "FORMAS DO CABEÇALHO",
    "ORDEM DAS REPROVAÇÕES",
    "CABEÇALHO AUSENTE OU SEM CLASSE",
    "LEITURA DO ARQUIVO",
    "RC DO real_main",
    "DESPACHO DO main",
    "GUARDA DA ENTRADA",
    "FLOOR BY NAME",
    "ENTRY BLOCK CALLS GUARD",
)
# Set to True by selftest_main() only after every control passed; read by the
# entry guard at the bottom, so a dispatch that skips the selftest fails.
_SELFTEST_RAN = False

_PREFIX = "check_self_registration_pinned.py: "
_SUMMARY = _PREFIX + "sitios={} classes={} aprovadas={} reprovadas={}\n"
_REPROVED = _PREFIX + "reprovacoes:\n"
_FINAL = _PREFIX + "self-registration pin violation found (GODS_LAWS.md GL-19/L-36; see message above)\n"
_USAGE = _PREFIX + "usage: check_self_registration_pinned.py <source-root-directory>\n"
# The two scanned directories, written by hand, joined the way the message joins them.
_WAYLAND = os.path.join("src", "platform", "wayland")
_WIN32 = os.path.join("src", "platform", "win32")
_EMPTY = (
    _PREFIX + "varredura vazia (0 sitio(s) de registro encontrado(s) sob "
    + _WAYLAND + "/" + _WIN32 + ") - GODS_LAWS.md GL-40\n"
)
_CPP = "void f() {{\n    {}\n}}\n"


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


def _selftest_failed(label, detail):
    print(f"selftest: controle {label} FALHOU ({detail})", file=sys.stderr)
    return False


def _pinned(root, subdir, name, call):
    _write(os.path.join(root, subdir, name + ".hpp"), _PINNED_HEADER_TEMPLATE.format(name=name))
    _write(os.path.join(root, subdir, name + ".cpp"), _CPP.format(call))


def _movable_message(root, subdir, name):
    header = os.path.join(root, subdir, name + ".hpp")
    cpp = os.path.join(root, subdir, name + ".cpp")
    return (
        f"{header}: class {name} registers `this` in {cpp} but does not delete BOTH move special "
        f"members ({name}(&&)=delete and operator=(&&)=delete) - GODS_LAWS.md GL-19/L-36 (FACADE-PIN, D-UAF-1)\n"
    )


def _selftest_expect(label, root, expected_result, expected_out, expected_err):
    result, code, out, err = _run_gate(lambda: check_self_registration_pinned(root))
    if result is not expected_result or code is not None or out != expected_out or err != expected_err:
        return f"{label}: resultado={result}, saída={code!r}, out={out!r}, err={err!r}"
    return None


def selftest_needles(scratch, capture):
    del capture
    root = os.path.join(scratch, "needles")
    _pinned(root, _WAYLAND, "a_listener", "wl_surface_add_listener(surface, &listener, this);")
    _pinned(root, _WAYLAND, "b_userdata", "::SetWindowLongPtrW(w, GWLP_USERDATA, p);")
    _pinned(root, _WIN32, "c_lpparam", "auto *self = static_cast<T *>(create->lpParam);")
    _pinned(root, _WIN32, "d_create", "::CreateWindowExW(0, cls, L\"\", 0, ::GetModuleHandleW(nullptr), this);")
    # Not sites: a needle only in a comment, a call without `this`, no needle
    # at all, a needle in a header only, and a .cpp outside the two directories.
    _write(os.path.join(root, _WAYLAND, "e_comment.cpp"), "// wl_surface_add_listener(s, l, this);\n/* GWLP_USERDATA lpParam */\n")
    _write(os.path.join(root, _WAYLAND, "e2_block.cpp"), "/*\n    wl_seat_add_listener(s, l, this);\n*/\n")
    _write(os.path.join(root, _WIN32, "f_helper.cpp"), _CPP.format("::CreateWindowExW(0, cls, L\"\", 0, nullptr);"))
    _write(os.path.join(root, _WAYLAND, "g_plain.cpp"), _CPP.format("int x = 0;"))
    _write(os.path.join(root, _WAYLAND, "h_header_only.hpp"), "class h_header_only {};\n// _add_listener(\nint lpParam;\n")
    _write(os.path.join(root, "src", "platform", "other", "i_elsewhere.cpp"), _CPP.format("x_add_listener(a, b, this);"))
    _write(os.path.join(root, _WAYLAND, "j_near_miss.cpp"), _CPP.format("int wl_add_listener_count = 0;"))
    problem = _selftest_expect("quatro agulhas", root, True, _SUMMARY.format(4, 4, 4, 0), "")
    if problem:
        return _selftest_failed("AGULHAS", problem)
    # Only win32 present: a missing subdirectory is skipped, the scan goes on.
    win_only = os.path.join(scratch, "win_only")
    _pinned(win_only, _WIN32, "k_win_only", "x_add_listener(a, b, this);")
    problem = _selftest_expect("só win32 presente", win_only, True, _SUMMARY.format(1, 1, 1, 0), "")
    if problem:
        return _selftest_failed("AGULHAS", problem)
    print("selftest: controle AGULHAS OK (4 sítios, 7 arquivos que não são sítio e raiz só com win32)")
    return True


def selftest_create_window_this(scratch, capture):
    del scratch, capture
    cases = (
        ("com this", "CreateWindowExW(0, a, b, this)", True),
        ("com nullptr", "CreateWindowExW(0, a, b, nullptr)", False),
        ("parêntese aninhado e this", "CreateWindowExW(0, ::GetModuleHandleW(nullptr), this)", True),
        ("this dentro do aninhado", "CreateWindowExW(0, f(this), nullptr)", True),
        ("palavra que contém this", "CreateWindowExW(0, thisptr, nullptr)", False),
        ("primeira sem, segunda com", "CreateWindowExW(0, nullptr) CreateWindowExW(1, this)", True),
        ("this fora da chamada", "CreateWindowExW(0, nullptr); use(this);", False),
        ("várias linhas", "CreateWindowExW(0,\n    a,\n    this)", True),
        ("sem chamada", "int this_value = 0;", False),
    )
    for label, text, expected in cases:
        seen = _create_window_ex_w_registers_this(text)
        if seen is not expected:
            return _selftest_failed("CreateWindowExW COM this", f"{label}: {seen!r}")
    print(f"selftest: controle CreateWindowExW COM this OK ({len(cases)} casos)")
    return True


def selftest_header_shapes(scratch, capture):
    del capture
    pinned_lines = "    {n}({n} &&) = delete;\n    {n} &operator=({n} &&) = delete;\n"
    shapes = (
        ("espaços livres", "class {n} {{\n    {n}( {n}&& ) = delete ;\n    {n} &operator = ( {n} && )=delete;\n}};\n", True),
        ("com classe base", "class {n} : public base {{\n" + pinned_lines + "}};\n", True),
        ("dois comentários de bloco em volta", "/* a */\nclass {n} {{\n" + pinned_lines + "}};\n/* b */\n", True),
        ("só o construtor", "class {n} {{\n    {n}({n} &&) = delete;\n}};\n", False),
        ("só a atribuição", "class {n} {{\n    {n} &operator=({n} &&) = delete;\n}};\n", False),
        ("default no lugar de delete", "class {n} {{\n    {n}({n} &&) = default;\n    {n} &operator=({n} &&) = default;\n}};\n", False),
        ("delete só no comentário", "class {n} {{\n// {n}({n} &&) = delete;\n/* {n} &operator=({n} &&) = delete; */\n}};\n", False),
        ("cópia apagada, não o movimento", "class {n} {{\n    {n}(const {n} &) = delete;\n    {n} &operator=(const {n} &) = delete;\n}};\n", False),
        ("nome de outra classe", "class {n} {{\n    other(other &&) = delete;\n    other &operator=(other &&) = delete;\n}};\n", False),
    )
    for index, (label, template, expected) in enumerate(shapes):
        root = os.path.join(scratch, f"shape_{index}")
        name = "shape_thing"
        _write(os.path.join(root, _WAYLAND, name + ".hpp"), template.format(n=name))
        _write(os.path.join(root, _WAYLAND, name + ".cpp"), _CPP.format("wl_seat_add_listener(s, &l, this);"))
        if expected:
            problem = _selftest_expect(label, root, True, _SUMMARY.format(1, 1, 1, 0), "")
        else:
            problem = _selftest_expect(label, root, False, _SUMMARY.format(1, 1, 0, 1),
                              _REPROVED + _movable_message(root, _WAYLAND, name))
        if problem:
            return _selftest_failed("FORMAS DO CABEÇALHO", problem)
    print(f"selftest: controle FORMAS DO CABEÇALHO OK ({len(shapes)} casos)")
    return True


# Eight movable classes in reverse alphabetical order, plus one in win32: the
# reprovals come out in sorted file order, wayland before win32.
_REVERSE_EIGHT = ("zeta", "theta", "sigma", "omega", "kappa", "gamma", "delta", "alpha")


def selftest_reproval_order(scratch, capture):
    del capture
    root = os.path.join(scratch, "order")
    _write(os.path.join(root, _WIN32, "beta.hpp"), _MOVABLE_HEADER_TEMPLATE.format(name="beta"))
    _write(os.path.join(root, _WIN32, "beta.cpp"), _CPP.format("x_add_listener(a, b, this);"))
    for name in _REVERSE_EIGHT:
        _write(os.path.join(root, _WAYLAND, name + ".hpp"), _MOVABLE_HEADER_TEMPLATE.format(name=name))
        _write(os.path.join(root, _WAYLAND, name + ".cpp"), _CPP.format("x_add_listener(a, b, this);"))
    _pinned(root, _WAYLAND, "pinned_one", "x_add_listener(a, b, this);")
    sorted_names = ("alpha", "delta", "gamma", "kappa", "omega", "sigma", "theta", "zeta")
    expected_err = _REPROVED + "".join(_movable_message(root, _WAYLAND, name) for name in sorted_names)
    expected_err += _movable_message(root, _WIN32, "beta")
    problem = _selftest_expect("nove reprovadas e uma aprovada", root, False, _SUMMARY.format(10, 10, 1, 9), expected_err)
    if problem:
        return _selftest_failed("ORDEM DAS REPROVAÇÕES", problem)
    print("selftest: controle ORDEM DAS REPROVAÇÕES OK (oito em ordem inversa, mais uma em win32)")
    return True


def _os_error_text(path):
    # The OS's own wording, read without the gate: the literal the message must carry.
    try:
        with open(path, "r", encoding="utf-8") as handle:
            handle.read()
    except OSError as exc:
        return str(exc)
    return ""


def selftest_missing_header_or_class(scratch, capture):
    del capture
    root = os.path.join(scratch, "missing")
    _write(os.path.join(root, _WAYLAND, "a_no_header.cpp"), _CPP.format("x_add_listener(a, b, this);"))
    _write(os.path.join(root, _WAYLAND, "b_no_class.hpp"), "// class b_no_class {\nstruct b_no_class {};\nclass forward_only;\n")
    _write(os.path.join(root, _WAYLAND, "b_no_class.cpp"), _CPP.format("x_add_listener(a, b, this);"))
    cpp = os.path.join(root, _WAYLAND, "a_no_header.cpp")
    hpp = os.path.join(root, _WAYLAND, "a_no_header.hpp")
    no_class = os.path.join(root, _WAYLAND, "b_no_class.hpp")
    expected_err = (
        _PREFIX + f"{hpp}: open refused ({_os_error_text(hpp)})\n" + _REPROVED
        + f"{cpp}: sibling header not found or unreadable ({hpp})\n"
        + f"{no_class}: no \"class NAME\" declaration found\n"
    )
    problem = _selftest_expect("sem cabeçalho e sem classe", root, False, _SUMMARY.format(2, 0, 0, 2), expected_err)
    if problem:
        return _selftest_failed("CABEÇALHO AUSENTE OU SEM CLASSE", problem)
    print("selftest: controle CABEÇALHO AUSENTE OU SEM CLASSE OK (2 casos)")
    return True


def selftest_read_errors(scratch, capture):
    del capture
    root = os.path.join(scratch, "read")
    # A directory named like a .cpp is refused and skipped; bytes that are not
    # UTF-8 are replaced, so the needle after them is still seen.
    a_dir = os.path.join(root, _WAYLAND, "a_directory.cpp")
    os.makedirs(a_dir, exist_ok=True)
    _write(os.path.join(root, _WAYLAND, "b_bytes.hpp"), _PINNED_HEADER_TEMPLATE.format(name="b_bytes"))
    with open(os.path.join(root, _WAYLAND, "b_bytes.cpp"), "wb") as handle:
        handle.write(b"\xff\xfe x_add_listener(a, b, this);\n")
    expected_err = _PREFIX + f"{a_dir}: open refused ({_os_error_text(a_dir)})\n"
    problem = _selftest_expect("diretório e bytes inválidos", root, True, _SUMMARY.format(1, 1, 1, 0), expected_err)
    if problem:
        return _selftest_failed("LEITURA DO ARQUIVO", problem)
    print("selftest: controle LEITURA DO ARQUIVO OK (2 casos)")
    return True


def selftest_real_main_exit(scratch, capture):
    del capture
    clean = os.path.join(scratch, "rc_clean")
    _pinned(clean, _WAYLAND, "ok_thing", "x_add_listener(a, b, this);")
    dirty = os.path.join(scratch, "rc_dirty")
    _write(os.path.join(dirty, _WAYLAND, "bad.hpp"), _MOVABLE_HEADER_TEMPLATE.format(name="bad"))
    _write(os.path.join(dirty, _WAYLAND, "bad.cpp"), _CPP.format("x_add_listener(a, b, this);"))
    empty = os.path.join(scratch, "rc_empty")
    os.makedirs(empty, exist_ok=True)
    a_file = os.path.join(scratch, "rc_file.txt")
    _write(a_file, "x\n")
    missing = os.path.join(scratch, "rc_missing")
    cases = (
        ("raiz limpa", [clean], None, _SUMMARY.format(1, 1, 1, 0), ""),
        ("raiz com classe móvel", [dirty], 1, _SUMMARY.format(1, 1, 0, 1),
         _REPROVED + _movable_message(dirty, _WAYLAND, "bad") + _FINAL),
        ("raiz sem sítio", [empty], 1, "", _EMPTY + _FINAL),
        ("raiz inexistente", [missing], 1, "", _PREFIX + f"directory not found: {missing}\n"),
        ("arquivo no lugar da raiz", [a_file], 1, "", _PREFIX + f"directory not found: {a_file}\n"),
        ("sem argumento", [], 1, "", _USAGE),
        ("dois argumentos", [clean, clean], 1, "", _USAGE),
    )
    for label, args, expected_code, expected_out, expected_err in cases:
        _result, code, out, err = _run_gate(lambda args=args: real_main(args))
        if code != expected_code or out != expected_out or err != expected_err:
            return _selftest_failed("RC DO real_main", f"{label}: saída={code!r}, out={out!r}, err={err!r}")
    print(f"selftest: controle RC DO real_main OK ({len(cases)} casos)")
    return True


def _selftest_dispatch_trap():
    raise RuntimeError("main() dispatched to the selftest")


def selftest_main_dispatch(scratch, capture):
    # main() sends a root to real_main(), never to the selftest, and
    # --selftest to the selftest (a trap here).
    del capture
    clean = os.path.join(scratch, "dispatch_clean")
    _pinned(clean, _WAYLAND, "ok_thing", "x_add_listener(a, b, this);")
    cases = (
        ("sem argumento", [SCRIPT_NAME], 1, "", _USAGE),
        ("raiz limpa", [SCRIPT_NAME, clean], None, _SUMMARY.format(1, 1, 1, 0), ""),
        ("--selftest vai ao selftest", [SCRIPT_NAME, "--selftest"], "exception RuntimeError", "", ""),
        ("--selftest com sufixo é uma raiz", [SCRIPT_NAME, "--selftest-x"], 1, "",
         _PREFIX + "directory not found: --selftest-x\n"),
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


def selftest_entry_guard(scratch, capture):
    # The entry guard turns a --selftest that never ran into exit 1 with its
    # literal message. The sentinel is set to False, then True, and restored.
    del scratch, capture
    cases = (
        ("não rodou", [SCRIPT_NAME, "--selftest"], False, 1,
         _PREFIX + "FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", [SCRIPT_NAME, "--selftest"], True, None, ""),
        ("modo real", [SCRIPT_NAME, "raiz"], False, None, ""),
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
    out_of_place = [
        name for index, name in enumerate(ran) if index >= len(expected) or name != expected[index]
    ]
    if not problems and out_of_place:
        problems.append(f"fora de ordem: {out_of_place}")
    return problems


def selftest_floor_control(scratch, capture):
    # Known-bad records: each must be named; the complete record passes.
    del scratch, capture
    names = SELFTEST_CONTROL_NAMES
    cases = (
        ("completo", list(names), []),
        ("removido", list(names[1:]), ["faltando: ['POSITIVO']"]),
        ("duplicado", list(names) + ["AGULHAS"], ["repetido: ['AGULHAS']"]),
        ("acrescentado (contagem acima)", list(names) + ["EXTRA"], ["sobrando: ['EXTRA']"]),
        ("trocado por duplicata", list(names[:-1]) + ["POSITIVO"],
         ["faltando: ['ENTRY BLOCK CALLS GUARD']", "repetido: ['POSITIVO']"]),
        ("trocado por True (sem registro)", list(names[:-1]), ["faltando: ['ENTRY BLOCK CALLS GUARD']"]),
        ("fora de ordem", [names[1], names[0]] + list(names[2:]), ["fora de ordem: ['NEGATIVO', 'POSITIVO']"]),
        ("vazio", [], [f"faltando: {list(names)}"]),
    )
    for label, ran, expected in cases:
        problems = _floor_problems(ran)
        if problems != expected:
            return _selftest_failed("FLOOR BY NAME", f"{label}: {problems!r}")
    print(f"selftest: controle FLOOR BY NAME OK ({len(cases)} casos)")
    return True


def _entry_block_lines(source_text):
    lines = source_text.splitlines()
    marker = 'if __name__ == "__main__":'
    if marker not in lines:
        return None
    start = lines.index(marker)
    return [line.strip() for line in lines[start + 1:] if line.strip()]


# In-process proof, read from this file's own text, that the entry block
# calls the guard right after main(). A sys.exit inside main() never reaches
# the guard, which is intended: the process already exits with that code, so
# the guard runs only when main() returns normally.
def selftest_entry_block_control(scratch, capture):
    del scratch, capture
    with open(__file__, "r", encoding="utf-8") as handle:
        block = _entry_block_lines(handle.read())
    if block != ["main()", "_check_selftest_ran(sys.argv)"]:
        return _selftest_failed("ENTRY BLOCK CALLS GUARD", f"bloco __main__: {block!r}")
    print("selftest: controle ENTRY BLOCK CALLS GUARD OK (main() seguido da guarda)")
    return True


def selftest_main():
    global _SELFTEST_RAN
    scratch = make_scratch_workdir()
    capture = _make_capture()
    ran = []

    def control(name, check):
        # Records the name of every control that actually runs, so a control
        # replaced by a literal disappears from the record and fails the floor.
        ran.append(name)
        return check(scratch, capture)

    try:
        controls = [
            control("POSITIVO", selftest_positive_control),
            control("NEGATIVO", selftest_negative_control),
            control("VARREDURA VAZIA", selftest_empty_scan_control),
            control("AGULHAS", selftest_needles),
            control("CreateWindowExW COM this", selftest_create_window_this),
            control("FORMAS DO CABEÇALHO", selftest_header_shapes),
            control("ORDEM DAS REPROVAÇÕES", selftest_reproval_order),
            control("CABEÇALHO AUSENTE OU SEM CLASSE", selftest_missing_header_or_class),
            control("LEITURA DO ARQUIVO", selftest_read_errors),
            control("RC DO real_main", selftest_real_main_exit),
            control("DESPACHO DO main", selftest_main_dispatch),
            control("GUARDA DA ENTRADA", selftest_entry_guard),
            control("FLOOR BY NAME", selftest_floor_control),
            control("ENTRY BLOCK CALLS GUARD", selftest_entry_block_control),
        ]
        problems = _floor_problems(ran)
        if problems:
            for problem in problems:
                print(f"{SCRIPT_NAME} --selftest: FALHOU (piso de controles: {problem})", file=sys.stderr)
            sys.exit(1)
        if not all(controls):
            print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
            sys.exit(1)
        # Evaluates the floor by itself, not through the `if` above: if that `if`
        # is removed while a control is a literal, this line still leaves the
        # sentinel off and the entry guard fails the run. When reached, the
        # `and all(controls)` part is already True (checked above), so the floor
        # is the only term that can turn it off.
        _SELFTEST_RAN = not _floor_problems(ran) and all(controls)
        print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


def _check_selftest_ran(argv):
    """Runs after main() returns: a --selftest that never reached the end of
    selftest_main() (a dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
    _check_selftest_ran(sys.argv)
