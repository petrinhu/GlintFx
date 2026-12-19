#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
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
# --selftest roda quatro controles em memoria (positivo, negativo, congelado,
# varredura vazia); nunca toca a arvore rastreada.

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
    """Return (texts, links). GATE-SYMLINK-ENUMERATION (slice 3): a symbolic
    link is not a file; it leaves the scan and is only counted, never opened."""
    out = subprocess.run(["git", "-C", root, "ls-files", "-z"], capture_output=True, check=False)
    if out.returncode != 0:
        raise SystemExit("check_law_prefix.py: git ls-files falhou em " + root)
    texts = []
    links = 0
    for p in out.stdout.decode("utf-8", "replace").split("\0"):
        if not p or not is_text(p):
            continue
        if os.path.islink(os.path.join(root, p)):
            links += 1
            continue
        texts.append(p)
    return texts, links


def read_text(root, rel):
    with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as fh:
        return fh.read()


def main(root):
    laws = law_numbers(read_text(root, "GODS_LAWS.md"))
    frozen = load_frozen(read_text(root, FROZEN_FILE))
    texts, links = tracked_texts(root)
    if links:
        print("check_law_prefix.py: %d vinculo(s) simbolico(s) fora da varredura (nao e arquivo; o alvo, se estiver no repo, e varrido pelo proprio caminho)" % links)
    files = {p: read_text(root, p) for p in texts}
    scanned, hits = scan(files, laws, frozen)
    print("check_law_prefix.py: %d arquivo(s) analisado(s), %d leis do projeto, %d citacao(oes) L-NN nova(s)"
          % (scanned, len(laws), len(hits)))
    for path, lineno, line in hits:
        print("  %s:%d: %s" % (path, lineno, line))
    if scanned == 0:
        print("check_law_prefix.py: varredura vazia (GL-40): reprova")
    return 0 if verdict(scanned, hits) else 1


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
        os.symlink("../include", os.path.join(root, "docs", "linkdir.md"))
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
    falhas += 0 if selftest_symlink_dir_control() else 1
    return 0 if falhas == 0 else 1


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        sys.exit(selftest())
    if len(sys.argv) != 2:
        sys.exit(2)
    sys.exit(main(sys.argv[1]))
