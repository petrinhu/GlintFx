#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_win32_last_error_cleared.py - CI gate for GODS_LAWS.md GL-22 (o
# SO relata o erro, a lib nunca inventa) and L-17 (lei do gemeo:
# achado de robustez nunca e' isolado, varre-se a superficie inteira
# atras do irmao). Every Win32/WGL call this project attributes to a
# `platform_failure` through `::GetLastError()` must have that thread-
# local value CLEARED (`::SetLastError(0);`) IMMEDIATELY before the
# call that might fail - GetLastError()'s own documentation says why
# (learn.microsoft.com/windows/win32/api/errhandlingapi/nf-
# errhandlingapi-getlasterror#remarks): "some functions set the last-
# error code to 0 on success and others do not" - without the clear, a
# call that fails WITHOUT itself calling SetLastError() hands back the
# RESIDUAL value of some earlier, unrelated, already-succeeded call.
#
# INCIDENTE-FONTE (medido no integrador, run 34171429194, "Windows -
# estatico"): swap_buffers() in src/platform/win32/wgl_context_
# adapter.cpp reported os_error_code=203 for a SwapBuffers() refusal -
# ERROR_ENVVAR_NOT_FOUND, "The system could not find the environment
# option that was entered" (learn.microsoft.com/windows/win32/debug/
# system-error-codes--0-499-), a code with NOTHING to do with
# presenting a frame. wgl_context_adapter.cpp was the ONE file under
# src/platform/win32/ that read ::GetLastError() at nine call sites
# without ever clearing it first - display_adapter.cpp, seat_
# adapter.cpp and window_adapter.cpp already cleared before every one
# of their own eleven sites, since this backend's own foundation.
#
# ENUMERACAO FECHADA (GODS_LAWS.md L-43, "quando o espaco de
# verificacao e pequeno e enumeravel, enumere-o inteiro"): the
# FALLIBLE_CALLS table below is every Win32/WGL call this project
# attributes through ::GetLastError() in these four files, as of this
# fatia - eleven already-correct sites (RegisterClassExW/CreateWindowExW
# x3/SetWindowLongPtrW/RegisterRawInputDevices/SetWindowTextW) plus the
# nine this fatia fixes (wglMakeCurrent counts twice, once per calling
# function). src/platform/win32/wgl_extension_loader.cpp calls GetDC()
# too, but never reads ::GetLastError() for ANY of its own failures
# (it only carries `.with_rejected_value(...)`, GODS_LAWS.md L-32: a
# pre-existing, separate gap this fatia's own scope does not touch) -
# deliberately NOT in the four-file list below, or this gate would
# accuse a call whose result this project never reads via GetLastError
# in the first place.
#
# WHAT "CLEARED IMMEDIATELY BEFORE" MEANS HERE: walking backward from
# the line where a FALLIBLE_CALLS pattern matches, over blank lines and
# whole-line `//` comments, the check accepts a `::SetLastError(0);`
# found within MAX_LOOKBACK lines - fifteen, comfortably above the
# widest real gap measured in this file set today (nine lines, seat_
# adapter.cpp's own SetWindowLongPtrW site, separated from its own
# clear by a multi-line comment block) - PROVIDED no OTHER entry of
# FALLIBLE_CALLS is crossed first (that would mean the clear found
# belongs to a DIFFERENT call, not this one, and is not proof of
# anything for the site under test).
#
# Usage:
#   check_win32_last_error_cleared.py <repo-root-directory>
#   check_win32_last_error_cleared.py --selftest

import os
import re
import shutil
import sys
import tempfile

SCRIPT_NAME = "check_win32_last_error_cleared.py"

WIN32_DIR = os.path.join("src", "platform", "win32")

# The five files (the pixel format cascade left wgl_context_adapter.cpp in D-SRGB-2) this project actually reads ::GetLastError() in - see
# the header comment above for why wgl_extension_loader.cpp is not one
# of them.
TARGET_FILES = (
    "display_adapter.cpp",
    "seat_adapter.cpp",
    "wgl_context_adapter.cpp",
    "wgl_pixel_format_cascade.cpp",
    "window_adapter.cpp",
)

# (label, compiled regex) - each regex matches the LINE where the real
# Win32/WGL call begins, never the report site further below/inside an
# `if`. Local names (fn/create/swap_interval, tied to their own m_dc/
# interval arguments) are the function-pointer indirections wgl_
# context_adapter.cpp resolves ARB/EXT entry points through - there is
# no fixed symbol name to match for those three.
#
# SetWindowLongPtrW and RegisterRawInputDevices each occur TWICE in
# these four files, and only ONE of the two occurrences is ever read
# back through ::GetLastError() - the other is a fire-and-forget call
# whose result nothing checks (display_adapter.cpp's own window_proc()
# sets GWLP_USERDATA during WM_NCCREATE and never inspects the return;
# seat_adapter.cpp's own close() unregisters raw input with RIDEV_
# REMOVE and never inspects it either). Their patterns below are
# narrowed to the EXACT shape only the checked occurrence has -
# GWLP_WNDPROC (never GWLP_USERDATA) for the first, an assignment
# (`= ::RegisterRawInputDevices(`, never a bare statement) for the
# second - so this gate never accuses a call this project does not
# even attempt to read the error of.
FALLIBLE_CALLS = tuple(
    (label, re.compile(pattern))
    for label, pattern in (
        ("RegisterClassExW", r"::RegisterClassExW\("),
        ("CreateWindowExW", r"::CreateWindowExW\("),
        ("SetWindowLongPtrW", r"::SetWindowLongPtrW\(window, GWLP_WNDPROC,"),
        ("RegisterRawInputDevices", r"= ::RegisterRawInputDevices\("),
        ("SetWindowTextW", r"::SetWindowTextW\("),
        # `dc` as well as `m_dc`: since D-SRGB-2 (S5) the choose is a free function taking the HDC.
        ("wglChoosePixelFormatARB (fn)", r"\bfn\((m_)?dc,"),
        ("DescribePixelFormat", r"::DescribePixelFormat\("),
        ("SetPixelFormat", r"::SetPixelFormat\("),
        ("wglCreateContextAttribsARB (create)", r"\bcreate\(m_dc,"),
        ("wglMakeCurrent", r"::wglMakeCurrent\(m_dc, m_context\)"),
        ("GetDC", r"::GetDC\(hwnd\)"),
        ("SwapBuffers", r"::SwapBuffers\(m_dc\)"),
        ("wglSwapIntervalEXT (swap_interval)", r"\bswap_interval\(interval\)"),
    )
)

_CLEAR_LINE = re.compile(r"^::SetLastError\(0\);$")

MAX_LOOKBACK = 15


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- codigo antes do comentario, e deteccao de linha em branco --------


def code_part(line):
    """Everything before the first `//` on the line - none of the
    thirteen FALLIBLE_CALLS patterns or the clear line ever appear
    after `//` in these four files (verified against the real tree
    before this gate was written), so this naive split is enough,
    without a full C++ tokenizer.
    """
    idx = line.find("//")
    return line if idx < 0 else line[:idx]


def is_blank(stripped_code):
    return stripped_code == ""


# A line that ends in `;`, `{` or `}` is a COMPLETE statement or block
# boundary on its own - if it is not the clear itself and not another
# fallible call, it blocks the walk (real code sits between the clear
# and our call). A line ending in anything else (an open `(`, a
# trailing `,`, a bare identifier) is a CONTINUATION of a multi-line
# statement whose closing sits at/after `call_index` - one directory
# over, seat_adapter.cpp's own SetWindowLongPtrW site is exactly this
# shape (`const auto previous = reinterpret_cast<WNDPROC>(` on its own
# line, the real call one line below) - skipped over, never mistaken
# for "real code in the way".
def is_statement_boundary(stripped_code):
    return stripped_code.endswith((";", "{", "}"))


# --- checagem por sitio -------------------------------------------------


def check_site(lines, call_index, label):
    """lines is 0-indexed; call_index is the 0-indexed line where the
    fallible call itself matched. Returns None when a valid, exclusive
    clear was found, or a violation reason string otherwise.
    """
    lookback_end = max(0, call_index - MAX_LOOKBACK)
    for j in range(call_index - 1, lookback_end - 1, -1):
        stripped = code_part(lines[j]).strip()
        if is_blank(stripped):
            continue
        if _CLEAR_LINE.match(stripped):
            return None
        # Any OTHER fallible call crossed first means whatever clear
        # exists further up (if any) belongs to THAT call, not this
        # one - stop here and reprova, rather than keep walking past
        # it into a different call's own clear.
        for other_label, other_pattern in FALLIBLE_CALLS:
            if other_pattern.search(stripped):
                return (
                    f"sem ::SetLastError(0); imediatamente antes - encontrado outro "
                    f"chamado Win32/WGL ({other_label}) primeiro, na linha {j + 1}"
                )
        if is_statement_boundary(stripped):
            return (
                f"sem ::SetLastError(0); imediatamente antes - a linha anterior real "
                f"({j + 1}) e' codigo, nao a limpeza"
            )
        # Continuation of the SAME multi-line statement as the call
        # (or as whatever sits between it and the call) - keep walking.
    return (
        f"sem ::SetLastError(0); nas {MAX_LOOKBACK} linhas anteriores "
        f"({label} na linha {call_index + 1})"
    )


def check_file(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            lines = handle.read().splitlines()
    except OSError as exc:
        return [(path, 0, f"open refused ({exc})")]

    violations = []
    for i, raw_line in enumerate(lines):
        code = code_part(raw_line)
        for label, pattern in FALLIBLE_CALLS:
            if pattern.search(code):
                reason = check_site(lines, i, label)
                if reason is not None:
                    violations.append((path, i + 1, f"{label}: {reason}"))
    return violations


# GODS_LAWS.md GL-40 (piso de varredura nao-vazia): zero files found is
# a broken scan, never "nothing to report".
def require_nonempty_scan(file_count):
    if file_count == 0:
        print(f"{SCRIPT_NAME}: varredura vazia (0 arquivos)", file=sys.stderr)
        return False
    return True


def target_paths(root):
    return [os.path.join(root, WIN32_DIR, name) for name in TARGET_FILES]


def check_win32_last_error_cleared(root):
    paths = [p for p in target_paths(root) if os.path.isfile(p)]
    if not require_nonempty_scan(len(paths)):
        return False

    violations = []
    for path in paths:
        violations.extend(check_file(path))

    if violations:
        print(
            f"{SCRIPT_NAME}: PROIBIDO (GODS_LAWS.md L-17/GL-22, o gemeo desta fatia):",
            file=sys.stderr,
        )
        for path, lineno, reason in violations:
            print(f"{path}:{lineno}: {reason}", file=sys.stderr)
        return False

    print(
        f"{SCRIPT_NAME}: 0 ocorrencia(s) em {len(paths)} arquivo(s) varrido(s), "
        f"{len(FALLIBLE_CALLS)} padrao(oes) de chamada verificados"
    )
    return True


# --- real mode -------------------------------------------------------


def real_main(args):
    if len(args) != 1:
        fail("usage: check_win32_last_error_cleared.py <repo-root-directory>")
    root = args[0]
    if not os.path.isdir(root):
        fail(f"directory not found: {root}")
    if not check_win32_last_error_cleared(root):
        fail("chamada Win32/WGL sem ::SetLastError(0); imediatamente antes (ver mensagem acima)")


# --- fixtures and controls for --selftest -----------------------------


def make_scratch_workdir():
    return tempfile.mkdtemp(prefix="glintfx-win32-last-error-selftest-", dir=os.environ.get("TMPDIR"))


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


def write_target(root, name, content):
    target_dir = os.path.join(root, WIN32_DIR)
    os.makedirs(target_dir, exist_ok=True)
    with open(os.path.join(target_dir, name), "w", encoding="utf-8") as handle:
        handle.write(content)


# Positive control: every fixture call, one per file, correctly cleared
# right before it (including a long-gap case, mirroring seat_adapter.
# cpp's own SetWindowLongPtrW site, to prove the lookback window and
# comment-skipping both work). Expected: passes.
def selftest_positive_control(scratch, capture):
    root = os.path.join(scratch, "positive")
    write_target(
        root,
        "display_adapter.cpp",
        "void open() {\n"
        "    ::SetLastError(0);\n"
        "    const ATOM atom = ::RegisterClassExW(&wc);\n"
        "    ::SetLastError(0);\n"
        "    HWND window = ::CreateWindowExW(0, name, L\"\", 0);\n"
        "}\n",
    )
    write_target(
        root,
        "seat_adapter.cpp",
        "void open() {\n"
        "    ::SetLastError(0);\n"
        "    // um comentario\n"
        "    // outro comentario, de proposito bem longo pra exercitar o lookback\n"
        "    // e mais um\n"
        "    // e mais um\n"
        "    // e mais um\n"
        "    // e mais um\n"
        "    const auto previous = reinterpret_cast<WNDPROC>(\n"
        "        ::SetWindowLongPtrW(window, GWLP_WNDPROC, proc));\n"
        "    ::SetLastError(0);\n"
        "    const BOOL registered = ::RegisterRawInputDevices(devices, 2, sizeof(RAWINPUTDEVICE));\n"
        "}\n",
    )
    write_target(
        root,
        "window_adapter.cpp",
        "void set_title() {\n"
        "    ::SetLastError(0);\n"
        "    if (::SetWindowTextW(m_window, wide.c_str()) == 0) {}\n"
        "}\n",
    )
    write_target(
        root,
        "wgl_context_adapter.cpp",
        "void set_pixel_format_once() {\n"
        "    ::SetLastError(0);\n"
        "    const bool ok = fn(m_dc, attribs, nullptr, 1, &format, &num_formats) != 0;\n"
        "    ::SetLastError(0);\n"
        "    if (::DescribePixelFormat(m_dc, chosen_format, size, &pfd) == 0) {}\n"
        "    ::SetLastError(0);\n"
        "    if (::SetPixelFormat(m_dc, chosen_format, &pfd) == 0) {}\n"
        "}\n"
        "void create_context() {\n"
        "    ::SetLastError(0);\n"
        "    HGLRC context = create(m_dc, nullptr, context_attribs);\n"
        "    ::SetLastError(0);\n"
        "    if (::wglMakeCurrent(m_dc, m_context) == 0) {}\n"
        "}\n"
        "void open() {\n"
        "    ::SetLastError(0);\n"
        "    m_dc = ::GetDC(hwnd);\n"
        "}\n"
        "void make_current() {\n"
        "    ::SetLastError(0);\n"
        "    if (::wglMakeCurrent(m_dc, m_context) == 0) {}\n"
        "}\n"
        "void swap_buffers() {\n"
        "    ::SetLastError(0);\n"
        "    if (::SwapBuffers(m_dc) == 0) {}\n"
        "}\n"
        "void call_swap_interval() {\n"
        "    ::SetLastError(0);\n"
        "    if (swap_interval(interval) == 0) {}\n"
        "}\n",
    )

    outcome = capture(lambda: check_win32_last_error_cleared(root))
    if outcome.result:
        print("selftest: controle POSITIVO OK (treze chamadas, todas limpas antes, aprovado)")
        return True
    print("selftest: controle POSITIVO FALHOU (fixture correta deveria ter sido aprovada)", file=sys.stderr)
    print(outcome.text, file=sys.stderr)
    return False


# Negative control: reproduces the EXACT incidente-fonte shape - a
# SwapBuffers() call with NO preceding clear at all. Expected: reprova,
# citing the file:line and naming SwapBuffers.
def selftest_negative_control_no_clear(scratch, capture):
    root = os.path.join(scratch, "negative_no_clear")
    write_target(
        root,
        "wgl_context_adapter.cpp",
        "void swap_buffers() {\n"
        "    if (::IsIconic(m_window) != 0) { return; }\n"
        "    if (::SwapBuffers(m_dc) == 0) {}\n"
        "}\n",
    )
    outcome = capture(lambda: check_win32_last_error_cleared(root))
    if outcome.result:
        print("selftest: controle NEGATIVO (sem limpeza) FALHOU (deveria ter reprovado)", file=sys.stderr)
        return False
    if "SwapBuffers" not in outcome.text or ":3:" not in outcome.text:
        print(
            "selftest: controle NEGATIVO (sem limpeza) FALHOU (reprovou, mas nao citou "
            "SwapBuffers na linha certa)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle NEGATIVO (sem limpeza) OK (reproduz o incidente-fonte, citado)")
    return True


# Negative control: the free-function form of the choose, `fn(dc,` with NO clear before it (since
# D-SRGB-2 the cascade calls it with the `dc` parameter, never `m_dc`). Expected: reprova, naming
# the wglChoosePixelFormatARB (fn) pattern on the right line. This is the shape that the pattern
# `\bfn\((m_)?dc,` exists to see; a pattern that only knew `m_dc` would pass this fixture.
def selftest_negative_control_free_function_choose(scratch, capture):
    root = os.path.join(scratch, "negative_free_function_choose")
    write_target(
        root,
        "wgl_pixel_format_cascade.cpp",
        "bool try_choose_format(HDC dc) {\n"
        "    int format = 0;\n"
        "    return fn(dc, attribs, nullptr, 1, &format, &num_formats) != 0;\n"
        "}\n",
    )
    outcome = capture(lambda: check_win32_last_error_cleared(root))
    if outcome.result:
        print("selftest: controle NEGATIVO (fn livre sem limpeza) FALHOU (deveria ter reprovado)", file=sys.stderr)
        return False
    if "wglChoosePixelFormatARB (fn)" not in outcome.text or ":3:" not in outcome.text:
        print(
            "selftest: controle NEGATIVO (fn livre sem limpeza) FALHOU (reprovou, mas nao citou "
            "wglChoosePixelFormatARB (fn) na linha certa)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle NEGATIVO (fn livre sem limpeza) OK (a forma livre do choose e' vista)")
    return True


# Negative control: the clear EXISTS, but a DIFFERENT fallible call sits
# between it and the call under test - the clear does not belong to
# THIS site. Expected: reprova, naming the call that was crossed.
def selftest_negative_control_wrong_owner(scratch, capture):
    root = os.path.join(scratch, "negative_wrong_owner")
    write_target(
        root,
        "wgl_context_adapter.cpp",
        "void open() {\n"
        "    ::SetLastError(0);\n"
        "    m_dc = ::GetDC(hwnd);\n"
        "    if (::SwapBuffers(m_dc) == 0) {}\n"
        "}\n",
    )
    outcome = capture(lambda: check_win32_last_error_cleared(root))
    if outcome.result:
        print("selftest: controle NEGATIVO (dono errado) FALHOU (deveria ter reprovado)", file=sys.stderr)
        return False
    if "GetDC" not in outcome.text:
        print(
            "selftest: controle NEGATIVO (dono errado) FALHOU (reprovou, mas nao citou "
            "GetDC como o chamado cruzado)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle NEGATIVO (dono errado) OK (chamado cruzado citado)")
    return True


# Empty-scan floor: none of the four target files exist. Expected:
# reprova with "varredura vazia".
def selftest_empty_scan_control(scratch, capture):
    root = os.path.join(scratch, "empty")
    os.makedirs(root, exist_ok=True)
    outcome = capture(lambda: check_win32_last_error_cleared(root))
    if outcome.result:
        print(
            "selftest: controle de VARREDURA VAZIA FALHOU (deveria recusar raiz sem os "
            "quatro arquivos-alvo, mas passou)",
            file=sys.stderr,
        )
        return False
    if "varredura vazia" not in outcome.text:
        print(
            "selftest: controle de VARREDURA VAZIA FALHOU (recusou, mas nao disse 'varredura vazia')",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle de VARREDURA VAZIA OK")
    return True


# Verdict controls: the controls above check the bool and look for a word in
# the merged output. The ones below pin, as literals written by hand, the exact
# lines, the bool and the exit code of every path of
# check_win32_last_error_cleared(), check_site(), check_file() and real_main(),
# the dispatch of main(), the entry guard and the floor. The floor compares the
# NAMES of the controls actually run (recorded by control()) with the literal
# tuple below: a control removed, duplicated, added or replaced by a literal
# fails naming the control at fault.
# The gate's own message texts copied below ("ocorrencia", "padrao(oes)",
# "gemeo", "codigo, nao a limpeza") keep the gate's wording without accents on
# purpose: this change is scoped to the selftest. Every message the selftest
# writes itself is pt-br with accents.
SELFTEST_CONTROL_NAMES = (
    "POSITIVO",
    "NEGATIVO (sem limpeza)",
    "NEGATIVO (dono errado)",
    "NEGATIVO (fn livre sem limpeza)",
    "VARREDURA VAZIA",
    "MOTIVOS LITERAIS",
    "PADRÕES",
    "JANELA DE BUSCA",
    "COMENTÁRIOS",
    "ORDEM DAS VIOLAÇÕES",
    "LINHAS DO VEREDITO",
    "LEITURA DO ARQUIVO",
    "RC DO real_main",
    "DESPACHO DO main",
    "GUARDA DA ENTRADA",
    "CHAMADA DA GUARDA",
    "RAMO DE FALHA",
    "VEREDITO DO SELFTEST",
    "FLOOR BY NAME",
)
# Set to True by _finish_selftest() only after every control passed; read by the
# entry guard at the bottom, so a dispatch that skips the selftest fails.
_SELFTEST_RAN = False

_PREFIX = "check_win32_last_error_cleared.py: "
_OK_LINE = _PREFIX + "0 ocorrencia(s) em {} arquivo(s) varrido(s), 13 padrao(oes) de chamada verificados\n"
_FORBIDDEN = _PREFIX + "PROIBIDO (GODS_LAWS.md L-17/GL-22, o gemeo desta fatia):\n"
_FINAL = _PREFIX + "chamada Win32/WGL sem ::SetLastError(0); imediatamente antes (ver mensagem acima)\n"
_EMPTY = _PREFIX + "varredura vazia (0 arquivos)\n"
_USAGE = _PREFIX + "usage: check_win32_last_error_cleared.py <repo-root-directory>\n"
_CLEAN_SWAP = "void swap_buffers() {\n    ::SetLastError(0);\n    if (::SwapBuffers(m_dc) == 0) {}\n}\n"
_DIRTY_SWAP = "void swap_buffers() {\n    if (::SwapBuffers(m_dc) == 0) {}\n}\n"
_BOUNDARY = "sem ::SetLastError(0); imediatamente antes - a linha anterior real ({}) e' codigo, nao a limpeza"
_CROSSED = "sem ::SetLastError(0); imediatamente antes - encontrado outro chamado Win32/WGL ({}) primeiro, na linha {}"
_WINDOW = "sem ::SetLastError(0); nas 15 linhas anteriores ({} na linha {})"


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


def _site(text, call_line):
    # check_site() on a literal text; call_line is 1-based, as the messages are.
    return check_site(text.splitlines(), call_line - 1, "SwapBuffers")


def selftest_literal_reasons(scratch, capture):
    del scratch, capture
    cases = (
        ("limpeza logo antes", "::SetLastError(0);\n::SwapBuffers(m_dc);\n", 2, None),
        ("código entre a limpeza e a chamada", "::SetLastError(0);\nint x = 0;\n::SwapBuffers(m_dc);\n", 3,
         _BOUNDARY.format(2)),
        ("bloco aberto antes", "void f() {\n::SwapBuffers(m_dc);\n", 2, _BOUNDARY.format(1)),
        ("bloco fechado antes", "}\n::SwapBuffers(m_dc);\n", 2, _BOUNDARY.format(1)),
        ("outra chamada cruzada", "::SetLastError(0);\nm_dc = ::GetDC(hwnd);\n::SwapBuffers(m_dc);\n", 3,
         _CROSSED.format("GetDC", 2)),
        ("continuação de várias linhas", "::SetLastError(0);\nconst auto x = f(\n    a,\n::SwapBuffers(m_dc));\n", 4,
         None),
        ("chamada na primeira linha", "::SwapBuffers(m_dc);\n", 1, _WINDOW.format("SwapBuffers", 1)),
        ("divisão entre a limpeza e a chamada", "::SetLastError(0);\nint x = a / b;\n::SwapBuffers(m_dc);\n", 3,
         _BOUNDARY.format(2)),
        ("limpeza com espaço no meio não vale", "::SetLastError( 0 );\n::SwapBuffers(m_dc);\n", 2,
         _BOUNDARY.format(1)),
        ("limpeza sem ponto e vírgula não vale", "::SetLastError(0)\n::SwapBuffers(m_dc);\n", 2,
         _WINDOW.format("SwapBuffers", 2)),
        ("limpeza com código na mesma linha não vale", "::SetLastError(0); int x = 0;\n::SwapBuffers(m_dc);\n", 2,
         _BOUNDARY.format(1)),
        ("limpeza com valor diferente de zero não vale", "::SetLastError(1);\n::SwapBuffers(m_dc);\n", 2,
         _BOUNDARY.format(1)),
    )
    for label, text, call_line, expected in cases:
        reason = _site(text, call_line)
        if reason != expected:
            return _selftest_failed("MOTIVOS LITERAIS", f"{label}: motivo={reason!r}")
    print(f"selftest: controle MOTIVOS LITERAIS OK ({len(cases)} casos)")
    return True


# One line each pattern must see and one near miss it must not: the label
# list is the literal FALLIBLE_CALLS order, so a pattern dropped, reordered,
# widened or narrowed changes the answer.
_PATTERN_LINES = (
    ("::RegisterClassExW(&wc);", ["RegisterClassExW"]),
    ("RegisterClassExW(&wc);", []),
    ("HWND w = ::CreateWindowExW(0, n, t, 0);", ["CreateWindowExW"]),
    ("::SetWindowLongPtrW(window, GWLP_WNDPROC, proc));", ["SetWindowLongPtrW"]),
    ("::SetWindowLongPtrW(window, GWLP_USERDATA, self);", []),
    ("const BOOL ok = ::RegisterRawInputDevices(d, 1, s);", ["RegisterRawInputDevices"]),
    ("::RegisterRawInputDevices(d, 1, s);", []),
    ("::SetWindowTextW(w, t);", ["SetWindowTextW"]),
    ("fn(dc, attribs, nullptr, 1, &f, &n);", ["wglChoosePixelFormatARB (fn)"]),
    ("fn(m_dc, attribs, nullptr, 1, &f, &n);", ["wglChoosePixelFormatARB (fn)"]),
    ("xfn(dc, attribs);", []),
    ("fn(hdc, attribs);", []),
    ("::DescribePixelFormat(m_dc, f, s, &p);", ["DescribePixelFormat"]),
    ("::SetPixelFormat(m_dc, f, &p);", ["SetPixelFormat"]),
    ("HGLRC c = create(m_dc, nullptr, a);", ["wglCreateContextAttribsARB (create)"]),
    ("recreate(m_dc, nullptr, a);", []),
    ("::wglMakeCurrent(m_dc, m_context);", ["wglMakeCurrent"]),
    ("::wglMakeCurrent(nullptr, nullptr);", []),
    ("m_dc = ::GetDC(hwnd);", ["GetDC"]),
    ("m_dc = ::GetDC(other);", []),
    ("::SwapBuffers(m_dc);", ["SwapBuffers"]),
    ("::SwapBuffers(other);", []),
    ("SwapBuffers(m_dc);", []),
    ("::SwapBuffers(m_dcX);", []),
    ("DescribePixelFormat(m_dc, f, s, &p);", []),
    ("::wglMakeCurrent(m_dc, m_contextX);", []),
    ("wglMakeCurrent(m_dc, m_context);", []),
    ("::GetDC(hwndX);", []),
    ("hfn(dc, attribs, nullptr, 1, &f, &n);", []),
    ("swap_interval(interval);", ["wglSwapIntervalEXT (swap_interval)"]),
    ("my_swap_interval(interval);", []),
    ("swap_interval(0);", []),
    ("::GetDC(hwnd); ::SwapBuffers(m_dc);", ["GetDC", "SwapBuffers"]),
)
_PATTERN_LABELS = [
    "RegisterClassExW", "CreateWindowExW", "SetWindowLongPtrW", "RegisterRawInputDevices", "SetWindowTextW",
    "wglChoosePixelFormatARB (fn)", "DescribePixelFormat", "SetPixelFormat", "wglCreateContextAttribsARB (create)",
    "wglMakeCurrent", "GetDC", "SwapBuffers", "wglSwapIntervalEXT (swap_interval)",
]


def selftest_patterns(scratch, capture):
    del scratch, capture
    labels = [label for label, _pattern in FALLIBLE_CALLS]
    if labels != _PATTERN_LABELS:
        return _selftest_failed("PADRÕES", f"rótulos={labels!r}")
    for line, expected in _PATTERN_LINES:
        seen = [label for label, pattern in FALLIBLE_CALLS if pattern.search(line)]
        if seen != expected:
            return _selftest_failed("PADRÕES", f"linha {line!r}: vistos={seen!r}")
    print(f"selftest: controle PADRÕES OK ({len(_PATTERN_LINES) + 1} casos)")
    return True


def selftest_lookback_window(scratch, capture):
    del scratch, capture
    # The clear exactly fifteen lines above the call is accepted; sixteen is not.
    at_fifteen = "::SetLastError(0);\n" + "\n" * 14 + "::SwapBuffers(m_dc);\n"
    at_sixteen = "::SetLastError(0);\n" + "\n" * 15 + "::SwapBuffers(m_dc);\n"
    comments = "::SetLastError(0);\n" + "    // nota\n" * 14 + "::SwapBuffers(m_dc);\n"
    cases = (
        ("limpeza a quinze linhas", at_fifteen, 16, None),
        ("limpeza a dezesseis linhas", at_sixteen, 17, _WINDOW.format("SwapBuffers", 17)),
        ("quatorze comentários no meio", comments, 16, None),
    )
    for label, text, call_line, expected in cases:
        reason = _site(text, call_line)
        if reason != expected:
            return _selftest_failed("JANELA DE BUSCA", f"{label}: motivo={reason!r}")
    print(f"selftest: controle JANELA DE BUSCA OK ({len(cases)} casos)")
    return True


def selftest_comments(scratch, capture):
    del capture
    root = os.path.join(scratch, "comments")
    # A call inside a comment at column 0 is not a call; a comment line that
    # ends in ';' between the clear and the call is not code.
    write_target(
        root, "wgl_context_adapter.cpp",
        "// ::SwapBuffers(m_dc) era chamado aqui;\n"
        "void f() {\n"
        "    ::SetLastError(0);\n"
        "// nota que termina em ponto e virgula;\n"
        "    if (::SwapBuffers(m_dc) == 0) {} // ::GetDC(hwnd) no comentario\n"
        "}\n",
    )
    result, code, out, err = _run_gate(lambda: check_win32_last_error_cleared(root))
    if result is not True or code is not None or out != _OK_LINE.format(1) or err != "":
        return _selftest_failed("COMENTÁRIOS", f"resultado={result}, saída={code!r}, out={out!r}, err={err!r}")
    pieces = (("sem barra", "abc", "abc"), ("barra no começo", "// x", ""), ("barra no meio", "a // b", "a "),
              ("barra simples", "a / b", "a / b"))
    for label, line, expected in pieces:
        if code_part(line) != expected:
            return _selftest_failed("COMENTÁRIOS", f"code_part {label}: {code_part(line)!r}")
    print(f"selftest: controle COMENTÁRIOS OK ({len(pieces) + 1} casos)")
    return True


# Eight fallible calls in REVERSE order of FALLIBLE_CALLS, none cleared: the
# violations must come out in line order, each naming the call just above it.
_REVERSE_EIGHT = (
    ("wglSwapIntervalEXT (swap_interval)", "swap_interval(interval);"),
    ("SwapBuffers", "::SwapBuffers(m_dc);"),
    ("GetDC", "m_dc = ::GetDC(hwnd);"),
    ("wglMakeCurrent", "::wglMakeCurrent(m_dc, m_context);"),
    ("wglCreateContextAttribsARB (create)", "create(m_dc, nullptr, attribs);"),
    ("SetPixelFormat", "::SetPixelFormat(m_dc, format, &pfd);"),
    ("DescribePixelFormat", "::DescribePixelFormat(m_dc, format, size, &pfd);"),
    ("wglChoosePixelFormatARB (fn)", "fn(m_dc, attribs, nullptr, 1, &format, &count);"),
)


def selftest_violation_order(scratch, capture):
    del capture
    root = os.path.join(scratch, "order")
    write_target(root, "wgl_context_adapter.cpp", "void f() {\n" + "".join(f"    {c}\n" for _l, c in _REVERSE_EIGHT) + "}\n")
    write_target(root, "display_adapter.cpp", "void g() {\n    ::RegisterClassExW(&wc);\n}\n")
    write_target(root, "window_adapter.cpp", "void h() {\n    ::SetWindowTextW(w, t);\n}\n")
    # Two calls on ONE line: their violations must come out in FALLIBLE_CALLS order.
    write_target(root, "seat_adapter.cpp", "void k() {\n    m_dc = ::GetDC(hwnd); ::SwapBuffers(m_dc);\n}\n")
    # The directory is written by hand, not read from WIN32_DIR.
    display = os.path.join(root, "src", "platform", "win32", "display_adapter.cpp")
    seat = os.path.join(root, "src", "platform", "win32", "seat_adapter.cpp")
    wgl = os.path.join(root, "src", "platform", "win32", "wgl_context_adapter.cpp")
    window = os.path.join(root, "src", "platform", "win32", "window_adapter.cpp")
    expected_err = _FORBIDDEN + f"{display}:2: RegisterClassExW: " + _BOUNDARY.format(1) + "\n"
    expected_err += f"{seat}:2: GetDC: " + _BOUNDARY.format(1) + "\n"
    expected_err += f"{seat}:2: SwapBuffers: " + _BOUNDARY.format(1) + "\n"
    expected_err += f"{wgl}:2: wglSwapIntervalEXT (swap_interval): " + _BOUNDARY.format(1) + "\n"
    for index in range(1, len(_REVERSE_EIGHT)):
        label, previous = _REVERSE_EIGHT[index][0], _REVERSE_EIGHT[index - 1][0]
        expected_err += f"{wgl}:{index + 2}: {label}: " + _CROSSED.format(previous, index + 1) + "\n"
    expected_err += f"{window}:2: SetWindowTextW: " + _BOUNDARY.format(1) + "\n"
    result, code, out, err = _run_gate(lambda: check_win32_last_error_cleared(root))
    if result is not False or code is not None or out != "" or err != expected_err:
        return _selftest_failed("ORDEM DAS VIOLAÇÕES", f"resultado={result}, saída={code!r}, err={err!r}")
    print(f"selftest: controle ORDEM DAS VIOLAÇÕES OK ({len(_REVERSE_EIGHT) + 4} violações na ordem do arquivo)")
    return True


def selftest_verdict_lines(scratch, capture):
    del capture
    full = os.path.join(scratch, "full")
    for name in TARGET_FILES:
        write_target(full, name, _CLEAN_SWAP)
    partial = os.path.join(scratch, "partial")
    literal_dir = os.path.join(partial, "src", "platform", "win32")
    os.makedirs(literal_dir, exist_ok=True)
    with open(os.path.join(literal_dir, "seat_adapter.cpp"), "w", encoding="utf-8") as handle:
        handle.write(_CLEAN_SWAP)
    # A directory named like a target file is not a file to scan.
    os.makedirs(os.path.join(partial, WIN32_DIR, "window_adapter.cpp"), exist_ok=True)
    only_dir = os.path.join(scratch, "only_dir")
    os.makedirs(os.path.join(only_dir, WIN32_DIR, "display_adapter.cpp"), exist_ok=True)
    cases = (
        ("cinco arquivos limpos", full, True, _OK_LINE.format(5), ""),
        ("um arquivo e um diretório", partial, True, _OK_LINE.format(1), ""),
        ("só um diretório", only_dir, False, "", _EMPTY),
        ("raiz inexistente", os.path.join(scratch, "none"), False, "", _EMPTY),
    )
    for label, root, expected_result, expected_out, expected_err in cases:
        result, code, out, err = _run_gate(lambda root=root: check_win32_last_error_cleared(root))
        if result is not expected_result or code is not None or out != expected_out or err != expected_err:
            return _selftest_failed("LINHAS DO VEREDITO", f"{label}: resultado={result}, saída={code!r}, out={out!r}, err={err!r}")
    print(f"selftest: controle LINHAS DO VEREDITO OK ({len(cases)} casos)")
    return True


def _os_error_text(path):
    # The OS's own wording, read without the gate: the literal the message must carry.
    try:
        with open(path, "r", encoding="utf-8") as handle:
            handle.read()
    except OSError as exc:
        return str(exc)
    return ""


def selftest_read_errors(scratch, capture):
    del capture
    a_dir = os.path.join(scratch, "a_directory.cpp")
    os.makedirs(a_dir, exist_ok=True)
    found = check_file(a_dir)
    expected = [(a_dir, 0, f"open refused ({_os_error_text(a_dir)})")]
    if found != expected:
        return _selftest_failed("LEITURA DO ARQUIVO", f"diretório: {found!r}")
    root = os.path.join(scratch, "invalid_utf8")
    write_target(root, "seat_adapter.cpp", "")
    with open(os.path.join(root, WIN32_DIR, "seat_adapter.cpp"), "wb") as handle:
        handle.write(b"\xff\xfe ::SwapBuffers(m_dc);\n")
    # Bytes that are not UTF-8 raise a non-OSError: the gate must never pass them.
    result, code, out, err = _run_gate(lambda: check_win32_last_error_cleared(root))
    if result is True or code != "exception UnicodeDecodeError" or out != "" or err != "":
        return _selftest_failed("LEITURA DO ARQUIVO", f"utf-8 inválido: resultado={result}, saída={code!r}, err={err!r}")
    print("selftest: controle LEITURA DO ARQUIVO OK (2 casos)")
    return True


def selftest_real_main_exit(scratch, capture):
    del capture
    clean = os.path.join(scratch, "rc_clean")
    write_target(clean, "wgl_context_adapter.cpp", _CLEAN_SWAP)
    dirty = os.path.join(scratch, "rc_dirty")
    write_target(dirty, "wgl_context_adapter.cpp", _DIRTY_SWAP)
    dirty_file = os.path.join(dirty, WIN32_DIR, "wgl_context_adapter.cpp")
    empty = os.path.join(scratch, "rc_empty")
    os.makedirs(empty, exist_ok=True)
    a_file = os.path.join(scratch, "rc_file.txt")
    with open(a_file, "w", encoding="utf-8") as handle:
        handle.write("x\n")
    missing = os.path.join(scratch, "rc_missing")
    cases = (
        ("raiz limpa", [clean], None, _OK_LINE.format(1), ""),
        ("raiz com violação", [dirty], 1, "",
         _FORBIDDEN + f"{dirty_file}:2: SwapBuffers: " + _BOUNDARY.format(1) + "\n" + _FINAL),
        ("raiz sem os arquivos", [empty], 1, "", _EMPTY + _FINAL),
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
    write_target(clean, "wgl_context_adapter.cpp", _CLEAN_SWAP)
    cases = (
        ("sem argumento", [SCRIPT_NAME], 1, "", _USAGE),
        ("raiz limpa", [SCRIPT_NAME, clean], None, _OK_LINE.format(1), ""),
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
         _GUARD_TEXT + "\n"),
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
    if not problems and list(ran) != expected:
        diverging = [name for pos, name in enumerate(ran) if pos >= len(expected) or name != expected[pos]]
        problems.append(f"fora de ordem: {diverging}")
    return problems


def selftest_floor_by_name(scratch, capture):
    # Known-bad records: each must be named; the complete record passes.
    del scratch, capture
    names = SELFTEST_CONTROL_NAMES
    cases = (
        ("completo", list(names), []),
        ("removido", list(names[1:]), ["faltando: ['POSITIVO']"]),
        ("duplicado", list(names) + ["COMENTÁRIOS"], ["repetido: ['COMENTÁRIOS']"]),
        ("acrescentado (contagem acima)", list(names) + ["EXTRA"], ["sobrando: ['EXTRA']"]),
        ("trocado por duplicata", list(names[:-1]) + ["POSITIVO"],
         ["faltando: ['FLOOR BY NAME']", "repetido: ['POSITIVO']"]),
        ("trocado por True (sem registro)", list(names[:-1]), ["faltando: ['FLOOR BY NAME']"]),
        ("fora de ordem", [names[1], names[0]] + list(names[2:]), [f"fora de ordem: {[names[1], names[0]]}"]),
        ("vazio", [], [f"faltando: {list(names)}"]),
    )
    for label, ran, expected in cases:
        problems = _floor_problems(ran)
        if problems != expected:
            return _selftest_failed("FLOOR BY NAME", f"{label}: {problems!r}")
    print(f"selftest: controle FLOOR BY NAME OK ({len(cases)} casos)")
    return True


_SELFTEST_PREFIX = "check_win32_last_error_cleared.py --selftest: "


def _finish_selftest(controls, ran):
    # The verdict of the selftest: the name floor first, then every control,
    # then the sentinel the entry guard reads. Returns only when it passes.
    global _SELFTEST_RAN
    problems = _floor_problems(ran)
    if problems:
        for problem in problems:
            print(_SELFTEST_PREFIX + f"FALHOU (piso de controles: {problem})", file=sys.stderr)
        sys.exit(1)
    if not all(controls):
        print(_SELFTEST_PREFIX + "FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    _SELFTEST_RAN = True
    print(_SELFTEST_PREFIX + f"os {len(controls)} controles OK")


def selftest_verdict(scratch, capture):
    # The verdict itself, with its seam restored in finally: a failing control
    # must give rc 1 with the message, a clean record rc None and the sentinel on.
    del scratch, capture
    names = list(SELFTEST_CONTROL_NAMES)
    failing = [True] * len(names)
    failing[3] = False
    short = names[1:]
    cases = (
        ("sem falha", [True] * len(names), names, None,
         _SELFTEST_PREFIX + f"os {len(names)} controles OK\n", ""),
        ("controle falho", failing, names, 1, "",
         _SELFTEST_PREFIX + "FALHOU (ver acima)\n"),
        ("piso sem o primeiro", [True] * len(short), short, 1, "",
         _SELFTEST_PREFIX + "FALHOU (piso de controles: faltando: ['POSITIVO'])\n"),
    )
    saved = globals()["_SELFTEST_RAN"]
    try:
        for label, controls, ran, expected_code, expected_out, expected_err in cases:
            globals()["_SELFTEST_RAN"] = False
            _result, code, out, err = _run_gate(lambda c=controls, r=ran: _finish_selftest(c, r))
            if code != expected_code or out != expected_out or err != expected_err:
                return _selftest_failed("VEREDITO DO SELFTEST", f"{label}: saída={code!r}, out={out!r}, err={err!r}")
            if (expected_code is None) != globals()["_SELFTEST_RAN"]:
                return _selftest_failed("VEREDITO DO SELFTEST", f"{label}: sentinela={globals()['_SELFTEST_RAN']!r}")
    finally:
        globals()["_SELFTEST_RAN"] = saved
    # The real entry path (_run_entry, the same finally the __main__ block uses):
    # a verdict or a bare exit 0 must leave the process with exit 1 unless the
    # green verdict was reached. Sentinel and exit restored in finally.
    entry_cases = (
        ("sem --selftest", ["x", "raiz"], lambda: None, None, "", ""),
        ("veredito verde", ["x", "--selftest"], lambda: _finish_selftest([True] * len(names), names), None,
         _SELFTEST_PREFIX + f"os {len(names)} controles OK\n", ""),
        ("controle falho", ["x", "--selftest"], lambda: _finish_selftest(failing, names), 1, "",
         _SELFTEST_PREFIX + "FALHOU (ver acima)\n" + _GUARD_TEXT + "\n"),
        ("saída zero do run", ["x", "--selftest"], lambda: sys.exit(0), 1, "", _GUARD_TEXT + "\n"),
        ("run sem veredito", ["x", "--selftest"], lambda: None, 1, "", _GUARD_TEXT + "\n"),
    )
    try:
        for label, argv, run, expected_code, expected_out, expected_err in entry_cases:
            globals()["_SELFTEST_RAN"] = False
            _result, code, out, err = _run_gate(lambda argv=argv, run=run: _run_entry(argv, run))
            if code != expected_code or out != expected_out or err != expected_err:
                return _selftest_failed("VEREDITO DO SELFTEST", f"entrada {label}: saída={code!r}, out={out!r}, err={err!r}")
    finally:
        globals()["_SELFTEST_RAN"] = saved
    print(f"selftest: controle VEREDITO DO SELFTEST OK ({len(cases) + len(entry_cases)} casos)")
    return True


def _main_block_calls(source):
    import ast

    calls = []
    for node in ast.parse(source).body:
        if isinstance(node, ast.If) and ast.unparse(node.test) == "__name__ == '__main__'":
            for stmt in node.body:
                if isinstance(stmt, ast.Expr) and isinstance(stmt.value, ast.Call):
                    calls.append(ast.unparse(stmt.value))
    return calls


def selftest_entry_block(scratch, capture):
    # Reads this file's own text (no child process): the __main__ block must
    # call main() and then the guard with sys.argv. Known-bad text: no guard.
    del scratch, capture
    expected = ["_run_entry(sys.argv, main)"]
    with open(__file__, "r", encoding="utf-8") as handle:
        source = handle.read()
    found = _main_block_calls(source)
    if found != expected:
        return _selftest_failed("CHAMADA DA GUARDA", f"bloco __main__: {found!r}")
    if _main_block_calls("if __name__ == '__main__':\n    main()\n") == expected:
        return _selftest_failed("CHAMADA DA GUARDA", "texto sem a guarda passou como se tivesse a guarda")
    print("selftest: controle CHAMADA DA GUARDA OK (2 casos)")
    return True


def selftest_failure_branch(scratch, capture):
    # A forged check_site makes the MOTIVOS control fail: it must return False
    # with its own message. The seam is restored in finally.
    del scratch, capture
    saved = globals()["check_site"]
    globals()["check_site"] = lambda lines, call_index, label: "motivo forçado"
    try:
        result, code, out, err = _run_gate(lambda: selftest_literal_reasons(None, None))
    finally:
        globals()["check_site"] = saved
    expected = "selftest: controle MOTIVOS LITERAIS FALHOU (limpeza logo antes: motivo='motivo forçado')\n"
    if result is not False or code is not None or out != "" or err != expected:
        return _selftest_failed("RAMO DE FALHA", f"resultado={result}, saída={code!r}, err={err!r}")
    print("selftest: controle RAMO DE FALHA OK (1 caso)")
    return True


def selftest_main():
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
            control("NEGATIVO (sem limpeza)", selftest_negative_control_no_clear),
            control("NEGATIVO (dono errado)", selftest_negative_control_wrong_owner),
            control("NEGATIVO (fn livre sem limpeza)", selftest_negative_control_free_function_choose),
            control("VARREDURA VAZIA", selftest_empty_scan_control),
            control("MOTIVOS LITERAIS", selftest_literal_reasons),
            control("PADRÕES", selftest_patterns),
            control("JANELA DE BUSCA", selftest_lookback_window),
            control("COMENTÁRIOS", selftest_comments),
            control("ORDEM DAS VIOLAÇÕES", selftest_violation_order),
            control("LINHAS DO VEREDITO", selftest_verdict_lines),
            control("LEITURA DO ARQUIVO", selftest_read_errors),
            control("RC DO real_main", selftest_real_main_exit),
            control("DESPACHO DO main", selftest_main_dispatch),
            control("GUARDA DA ENTRADA", selftest_entry_guard),
            control("CHAMADA DA GUARDA", selftest_entry_block),
            control("RAMO DE FALHA", selftest_failure_branch),
            control("VEREDITO DO SELFTEST", selftest_verdict),
            control("FLOOR BY NAME", selftest_floor_by_name),
        ]
        _finish_selftest(controls, ran)
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


_GUARD_TEXT = f"{SCRIPT_NAME}: FALHOU: --selftest não chegou ao veredito verde (não rodou, ou um controle reprovou)"


def _check_selftest_ran(argv):
    """Runs after main() returns or leaves by any exit: a --selftest that never
    reached the green verdict (not run, dispatch removed, or a control failed)
    must exit 1."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(_GUARD_TEXT, file=sys.stderr)
        sys.exit(1)


def _run_entry(argv, run):
    # The exit of the selftest does not depend on the failing branch alone: any
    # exit from run() (a sys.exit(0) included) passes through this finally, and
    # a --selftest without the green verdict replaces it with exit 1.
    try:
        run()
    finally:
        _check_selftest_ran(argv)


if __name__ == "__main__":
    _run_entry(sys.argv, main)
