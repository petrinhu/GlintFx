#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_law_prefix.py - portao do prefixo de lei (LAW-PREFIX-GUARD,
# D-W8-2070, decisao do lider de 09/12/2026, 14:18).
#
# Desde 28/11/2026 as leis deste projeto se chamam GL-NN (preambulo de
# GODS_LAWS.md, item 8). L-NN sem prefixo e lei global. Este portao reprova
# citacao nova de L-NN quando o numero existe nas leis do projeto e a linha
# nao traz a marca "global".
#
# Congelados: os arquivos listados em check_law_prefix_frozen.txt (historico
# anterior ao corte) ficam de fora. Limite declarado: um arquivo congelado
# que ganhe citacao nova nao e pego por este portao.
#
# Limite declarado: o portao nao le a lei global (~/.claude/GODS_LAWS.md),
# porque ela nao existe no CI. Um L-NN cujo numero nao existe nas leis do
# projeto passa sem marca, e isso e o certo: ele so pode ser global.
#
# GL-40 (piso de varredura nao-vazia): zero arquivo analisado reprova.
#
# Usage:
#   check_law_prefix.py <repo-root>
#   check_law_prefix.py --selftest
#
# Symbolic link: only a link to a DIRECTORY leaves the scan (it is counted
# and declared). A BROKEN or CYCLIC link (islink and not exists) also leaves
# the scan, with its own count and a distinct message, and is never read.
# A link to a file is still read through the link's own path, as before.
#
# --selftest runs eight in-memory controls (positive, negative, frozen, empty
# scan, link to directory, link to file, broken link, link cycle) plus the
# guard proof for the link controls; it never touches the tracked tree.

import contextlib
import io
import os
import re
import subprocess
import sys
import tempfile

PREFIX_RE = re.compile(r"(?<![A-Za-z0-9_-])L-(\d{1,3})(?![0-9])")
TEXT_EXT = (".md", ".py", ".cpp", ".hpp", ".txt", ".cmake", ".sh", ".yml", ".json")
FROZEN_FILE = "tests/tools/check_law_prefix_frozen.txt"


def scan(files, laws, frozen):
    """Return (analisados, citacoes) para o texto de cada arquivo em `files`."""
    scanned = 0
    hits = []
    for path in sorted(files):
        if path in frozen:
            continue
        scanned += 1
        for lineno, line in enumerate(files[path].split("\n"), start=1):
            if "global" in line.lower():
                continue
            for m in PREFIX_RE.finditer(line):
                if str(int(m.group(1))) in laws:
                    hits.append((path, lineno, line.strip()[:120]))
    return scanned, hits


def verdict(scanned, hits):
    """Passa so com varredura nao-vazia (GL-40) e nenhuma citacao nova."""
    return scanned > 0 and not hits


def law_numbers(text):
    return {str(int(n)) for n in re.findall(r"^## GL-(\d+)\s*$", text, re.M)}


def load_frozen(text):
    return {ln.strip() for ln in text.split("\n") if ln.strip() and not ln.lstrip().startswith("#")}


def is_text(path):
    return path.endswith(TEXT_EXT) or os.path.basename(path) == "CMakeLists.txt"


def tracked_texts(root):
    """Return (texts, links, broken). GATE-SYMLINK-ENUMERATION (slice 3, refinement):
    only a symbolic link to a DIRECTORY leaves the scan and is only counted,
    never opened (reading it raised IsADirectoryError). A link to a file is
    kept and read through the link; a broken link (or a cycle) leaves the scan
    and is only counted, never read."""
    out = subprocess.run(["git", "-C", root, "ls-files", "-z"], capture_output=True, check=False)
    if out.returncode != 0:
        raise SystemExit("check_law_prefix.py: git ls-files falhou em " + root)
    texts = []
    links = 0
    broken = 0
    for p in out.stdout.decode("utf-8", "replace").split("\0"):
        if not p or not is_text(p):
            continue
        full = os.path.join(root, p)
        if os.path.islink(full) and os.path.isdir(full):
            links += 1
            continue
        if os.path.islink(full) and not os.path.exists(full):
            broken += 1
            continue
        texts.append(p)
    return texts, links, broken


def read_text(root, rel):
    with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as fh:
        return fh.read()


def main(root):
    laws = law_numbers(read_text(root, "GODS_LAWS.md"))
    frozen = load_frozen(read_text(root, FROZEN_FILE))
    texts, links, broken = tracked_texts(root)
    if links:
        print("check_law_prefix.py: %d vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)" % links)
    if broken:
        print("check_law_prefix.py: %d vinculo(s) simbolico(s) quebrado(s) ou em ciclo fora da varredura (nao lido)" % broken)
    files = {p: read_text(root, p) for p in texts}
    scanned, hits = scan(files, laws, frozen)
    print("check_law_prefix.py: %d arquivo(s) analisado(s), %d leis do projeto, %d citacao(oes) L-NN nova(s)"
          % (scanned, len(laws), len(hits)))
    for path, lineno, line in hits:
        print("  %s:%d: %s" % (path, lineno, line))
    if scanned == 0:
        print("check_law_prefix.py: varredura vazia (GL-40): reprova")
    return 0 if verdict(scanned, hits) else 1


def _symlink_or_skip(target, link, is_dir):
    """GATE-SYMLINK-ENUMERATION: create link -> target with a relative target
    resolved from the link's own directory (native separators), and with
    target_is_directory for a directory target (on Windows the flag decides
    the kind of link). Returns False when the platform refuses symlinks
    (no privilege): the control is then declared as skipped, never silent."""
    assert os.path.exists(target), "alvo do vinculo nao existe: %s" % target
    rel = os.path.relpath(target, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print("selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: %s)" % exc)
        return False
    return True


def selftest_symlink_dir_control():
    """GATE-SYMLINK-ENUMERATION (slice 3): a tracked symlink to a directory
    with a text name (.md) is not a file. Before the fix, reading it raised
    IsADirectoryError and the gate died with a traceback. It must now be
    skipped, declared with a count, and the repo must pass (rc 0)."""
    with tempfile.TemporaryDirectory() as root:
        os.makedirs(os.path.join(root, "docs"))
        os.makedirs(os.path.join(root, "include"))
        os.makedirs(os.path.join(root, "tests", "tools"))
        with open(os.path.join(root, "GODS_LAWS.md"), "w", encoding="utf-8") as fh:
            fh.write("## GL-17\n")
        with open(os.path.join(root, FROZEN_FILE), "w", encoding="utf-8") as fh:
            fh.write("")
        with open(os.path.join(root, "docs", "real.md"), "w", encoding="utf-8") as fh:
            fh.write("GL-17 ok\n")
        if not _symlink_or_skip(os.path.join(root, "include"), os.path.join(root, "docs", "linkdir.md"), True):
            return None
        subprocess.run(["git", "-C", root, "init", "-q"], check=True)
        subprocess.run(["git", "-C", root, "add", "--", "docs", "GODS_LAWS.md", "tests"], check=True)
        buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(buf):
                rc = main(root)
        except Exception as exc:
            print("selftest: SYMLINK-DIR-LAW-PREFIX FALHOU (vinculo para diretorio derrubou o portao: %s)" % exc, file=sys.stderr)
            return False
    text = buf.getvalue()
    if rc != 0 or "1 vinculo(s) simbolico(s)" not in text:
        print("selftest: SYMLINK-DIR-LAW-PREFIX FALHOU (rc=%d, vinculo nao pulado e declarado com contagem):\n%s" % (rc, text), file=sys.stderr)
        return False
    print("selftest: SYMLINK-DIR-LAW-PREFIX OK (vinculo para diretorio com nome .md e pulado e declarado, nunca lido como arquivo)")
    return True


def selftest_symlink_file_control():
    """GATE-SYMLINK-ENUMERATION (refinement): a tracked symlink to a FILE is
    still a file. It is read through the link, as on origin/main, so a real
    violation in the target must still be accused (L-NN citation in a .md
    alias pointing to a data file). Dropping every link made it green."""
    with tempfile.TemporaryDirectory() as root:
        os.makedirs(os.path.join(root, "docs"))
        os.makedirs(os.path.join(root, "src"))
        os.makedirs(os.path.join(root, "tests", "tools"))
        with open(os.path.join(root, "GODS_LAWS.md"), "w", encoding="utf-8") as fh:
            fh.write("## GL-17\n")
        with open(os.path.join(root, FROZEN_FILE), "w", encoding="utf-8") as fh:
            fh.write("")
        with open(os.path.join(root, "src", "data.toml"), "w", encoding="utf-8") as fh:
            fh.write("decidido em " + "L" + "-17\n")
        if not _symlink_or_skip(os.path.join(root, "src", "data.toml"), os.path.join(root, "docs", "alias.md"), False):
            return None
        subprocess.run(["git", "-C", root, "init", "-q"], check=True)
        subprocess.run(["git", "-C", root, "add", "--", "docs", "src", "GODS_LAWS.md", "tests"], check=True)
        buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(buf):
                rc = main(root)
        except Exception as exc:
            print("selftest: SYMLINK-ARQUIVO-LAW-PREFIX FALHOU (vinculo para arquivo derrubou o portao: %s)" % exc, file=sys.stderr)
            return False
    text = buf.getvalue()
    if rc != 1 or "1 citacao(oes) L-NN nova(s)" not in text or "docs/alias.md:1" not in text:
        print("selftest: SYMLINK-ARQUIVO-LAW-PREFIX FALHOU (rc=%d, citacao no alvo do vinculo para arquivo nao foi pega):\n%s" % (rc, text), file=sys.stderr)
        return False
    print("selftest: SYMLINK-ARQUIVO-LAW-PREFIX OK (vinculo para arquivo e lido pelo caminho do vinculo; citacao no alvo e pega)")
    return True


def _raw_symlink_or_skip(rel_target, link):
    """CHECK-LAW-PREFIX-LINK-QUEBRADO: creates link -> rel_target WITHOUT
    requiring the target to exist (broken and cyclic links need that). Without
    symlink privilege it returns False and the control declares itself skipped."""
    try:
        os.symlink(rel_target, link)
    except (OSError, NotImplementedError) as exc:
        print("selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: %s)" % exc)
        return False
    return True


def _broken_link_repo(root, links):
    """Builds a tree with one real file and the links given in `links`
    ({relative_link_path: relative_target}); every path is tracked by git."""
    os.makedirs(os.path.join(root, "docs"))
    os.makedirs(os.path.join(root, "tests", "tools"))
    with open(os.path.join(root, "GODS_LAWS.md"), "w", encoding="utf-8") as fh:
        fh.write("## GL-17\n")
    with open(os.path.join(root, FROZEN_FILE), "w", encoding="utf-8") as fh:
        fh.write("")
    with open(os.path.join(root, "docs", "real.md"), "w", encoding="utf-8") as fh:
        fh.write("GL-17 ok\n")
    for link, target in links.items():
        if not _raw_symlink_or_skip(target, os.path.join(root, link)):
            return False
    subprocess.run(["git", "-C", root, "init", "-q"], check=True)
    subprocess.run(["git", "-C", root, "add", "--", "docs", "GODS_LAWS.md", "tests"], check=True)
    return True


def _run_link_control(failure_name, root, expected_text):
    """Runs main() over the tree and requires: rc 0 (the broken link does not
    kill the gate), its own declared count, and the real file scanned."""
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf):
            rc = main(root)
    except Exception as exc:
        print("selftest: %s FALHOU (vinculo quebrado/ciclo derrubou o portao: %s)" % (failure_name, exc), file=sys.stderr)
        return False
    text = buf.getvalue()
    # real.md, GODS_LAWS.md and the frozen-list file (.txt): 3 text files scanned.
    if rc != 0 or expected_text not in text or "3 arquivo(s) analisado(s)" not in text:
        print("selftest: %s FALHOU (rc=%d, contagem propria ausente ou arquivo real nao varrido):\n%s" % (failure_name, rc, text), file=sys.stderr)
        return False
    print("selftest: %s OK (vinculo quebrado ou em ciclo sai da varredura, contado e declarado, nunca lido)" % failure_name)
    return True


def selftest_broken_link_control():
    """CHECK-LAW-PREFIX-LINK-QUEBRADO: a BROKEN symbolic link (target that does
    not exist) leaves the scan with its own count and a distinct message,
    without being read. Before the fix, reading the target raised
    FileNotFoundError and rc was 1."""
    with tempfile.TemporaryDirectory() as root:
        if not _broken_link_repo(root, {os.path.join("docs", "quebrado.md"): os.path.join("..", "nao_existe.md")}):
            return None
        return _run_link_control("BROKEN-LINK-LAW-PREFIX", root,
                                 "1 vinculo(s) simbolico(s) quebrado(s) ou em ciclo")


def selftest_cycle_link_control():
    """CHECK-LAW-PREFIX-LINK-QUEBRADO: two links in a CYCLE (a.md -> b.md ->
    a.md) never exist as a file; treated like broken links, they leave the
    scan and are counted. Before the fix, reading the cycle raised ELOOP and rc
    was 1."""
    with tempfile.TemporaryDirectory() as root:
        links = {os.path.join("docs", "a.md"): "b.md", os.path.join("docs", "b.md"): "a.md"}
        if not _broken_link_repo(root, links):
            return None
        return _run_link_control("CYCLE-LINK-LAW-PREFIX", root,
                                 "2 vinculo(s) simbolico(s) quebrado(s) ou em ciclo")


def link_guard_rejects(skipped, total, os_name):
    """GATE-SYMLINK-ENUMERATION guard: when EVERY link control is skipped on
    posix, nothing proves the link handling, so the gate reprova. A partial
    skip is declared, never a failure."""
    return skipped == total and os_name == "posix"


def run_link_controls(os_name=os.name):
    """Runs the four link controls and applies the guard. Returns the failure count."""
    link_controls = (
        selftest_symlink_dir_control,
        selftest_symlink_file_control,
        selftest_broken_link_control,
        selftest_cycle_link_control,
    )
    failures = 0
    skipped = 0
    for ctrl in link_controls:
        result = ctrl()
        if result is None:
            skipped += 1
        else:
            failures += 0 if result else 1
    if link_guard_rejects(skipped, len(link_controls), os_name):
        print("selftest: TODOS os controles de vinculo PULADOS num Linux (reprova: sem prova do GATE-SYMLINK-ENUMERATION)", file=sys.stderr)
        failures += 1
    elif skipped:
        print("selftest: controles de vinculo PULADOS (sem privilegio): %d de %d, declarados" % (skipped, len(link_controls)))
    return failures


def _fake_symlink(fail_on):
    """os.symlink stand-in that refuses the links whose basename is in
    `fail_on` (None refuses every link), and creates the others for real."""
    real = os.symlink

    def fake(src, dst, *args, **kwargs):
        if fail_on is None or os.path.basename(dst) in fail_on:
            raise OSError("simulado: sem privilegio para vinculo simbolico")
        return real(src, dst, *args, **kwargs)

    return fake


def selftest_guard_e2e():
    """Proves the guard with the real count of four. (a) Every link control
    skipped on posix reprova. (b) Only the two new controls skipped is a
    declared skip, rc 0. Mutant `== 2` fails (a) (no reprova) and (b) (a
    declared skip turns into a reprova)."""
    real = os.symlink
    checks = []
    for label, fail_on, expected in (
        ("todos os quatro pulados reprova", None, 1),
        ("so os dois novos pulados e declarado", {"quebrado.md", "a.md", "b.md"}, 0),
    ):
        os.symlink = _fake_symlink(fail_on)
        buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
                got = run_link_controls(os_name="posix")
        finally:
            os.symlink = real
        ok = got == expected
        checks.append(ok)
        print(("OK   " if ok else "FALHA ") + "guarda de vinculo: " + label + " (falhas=%d, esperado=%d)" % (got, expected))
    pure = (
        link_guard_rejects(4, 4, "posix") is True,
        link_guard_rejects(2, 4, "posix") is False,
        link_guard_rejects(4, 4, "nt") is False,
    )
    checks.extend(pure)
    print(("OK   " if all(pure) else "FALHA ") + "guarda de vinculo: funcao pura (4/4 posix, 2/4 posix, 4/4 nt)")
    return 0 if all(checks) else 1


def selftest():
    prefix = "L" + "-"  # o literal L-NN nao aparece no fonte deste portao
    controls = [
        ("positivo: L-NN de numero do projeto, sem marca, reprova",
         {"novo.md": "decidido em " + prefix + "17 hoje"}, {"17"}, set(), False),
        ("negativo: GL-NN, L-NN com marca global e numero so global passam",
         {"novo.md": "GL-17 e " + prefix + "17 global", "outro.md": prefix + "48 ok"},
         {"17"}, set(), True),
        ("congelado: arquivo na lista de congelados fica de fora",
         {"antigo.md": prefix + "17", "novo.md": "GL-17"}, {"17"}, {"antigo.md"}, True),
        ("piso: varredura vazia reprova",
         {}, {"17"}, set(), False),
    ]
    falhas = 0
    for nome, files, laws, frozen, esperado in controls:
        scanned, hits = scan(files, laws, frozen)
        obtido = verdict(scanned, hits)
        ok = obtido == esperado
        falhas += 0 if ok else 1
        print(("OK   " if ok else "FALHA ") + nome + " (analisados=%d, citacoes=%d)" % (scanned, len(hits)))
    falhas += run_link_controls()
    falhas += selftest_guard_e2e()
    return 0 if falhas == 0 else 1


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        sys.exit(selftest())
    if len(sys.argv) != 2:
        sys.exit(2)
    sys.exit(main(sys.argv[1]))
