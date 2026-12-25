#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_machine_paths.py - W8 deep verification C7-1 (D-W8-2025; AUDITORIAS.md chapter 7; the leader's
# answer of 20/11/2026: "Corrigir daqui para frente"). No tracked text file names the home directory of
# a person's machine. Test tooling, not product code. Standard library only (GL-07 of the project).
#
# TWO RULES, and neither freezes a fact of one machine (memory "portao que congela um fato do ambiente"):
#   A. the home directory of WHOEVER RUNS the gate, read at run time (os.path.expanduser("~")), compared
#      without case. On the leader's machine it is his; on another developer's, theirs. It is never
#      written in this file, so the gate itself names nobody.
#   B. the shape of a POSIX home, /home/<name>/ or /Users/<name>/, for any <name> outside the closed
#      list PLACEHOLDERS: the stand-ins this repository uses on purpose in examples and tests (x, user,
#      usuario) and the GitHub runner's account (runner), which is nobody's machine. A name made only of
#      dots ("...") is an elision, not a name. Windows paths are out on purpose: the ones in this
#      repository are the runner's (RUNNER~1) and the test VM's own account (glintfx), by design.
#
# The universe is `git ls-files` of the root (one process); a file with a NUL byte in its first 8 KiB is
# binary and skipped, and the count says so. A symlink to a DIRECTORY is out of the scan and counted
# (GATE-SYMLINK-ENUMERATION). A tracked entry that is not a file (a broken link, a submodule, a sparse-checkout
# hole, a file removed without git rm) is COUNTED in `ausentes` and DECLARED on the output; it does NOT reprove
# (the leader's order of 20/11/2026 covers directory links only; the broader reproval was reverted 19/12/2026).
# FAIL-CLOSED (GL-40): zero files analysed fails.
#
# USAGE: check_machine_paths.py <repository_root>
#        check_machine_paths.py --selftest
import contextlib
import io
import os
import re
import subprocess
import sys
import tempfile

from selftest_controls import CHECKS, check

PLACEHOLDERS = frozenset({"x", "user", "usuario", "runner"})
HOME_SHAPE = re.compile(r"(?<![A-Za-z0-9_.-])/(?:home|Users)/([A-Za-z0-9._-]+)/")


def own_home():
    home = os.path.expanduser("~").rstrip("/")
    return home if home.count("/") >= 2 else ""


def findings_in_text(text, home):
    """The (line number, reason) of every machine path in one text."""
    found = []
    home_lower = home.lower()
    for number, line in enumerate(text.splitlines(), 1):
        if home and home_lower in line.lower():
            found.append((number, "a pasta pessoal de quem roda o portao"))
            continue
        for match in HOME_SHAPE.finditer(line):
            name = match.group(1)
            if name in PLACEHOLDERS or set(name) == {"."}:
                continue
            found.append((number, "uma pasta pessoal (/home ou /Users com nome)"))
            break
    return found


def tracked_files(root):
    out = subprocess.run(["git", "-C", root, "ls-files", "-z"], capture_output=True, check=True)
    return [name for name in out.stdout.decode("utf-8").split("\0") if name]


def is_directory_symlink(root, name):
    full = os.path.join(root, *name.split("/"))
    return os.path.islink(full) and os.path.isdir(full)


def split_directory_symlinks(root, names):
    """Vinculo simbolico para DIRETORIO sai da varredura e e contado: open()
    recusa um diretorio, e um diretorio nao e arquivo a julgar. Vinculo para
    arquivo, ou quebrado, continua na lista e e lido (ou contado como
    ausente). Retorna (nomes_que_ficam, quantos_saem)."""
    kept = []
    dir_links = 0
    for name in names:
        if is_directory_symlink(root, name):
            dir_links += 1
        else:
            kept.append(name)
    return kept, dir_links


def read_text(path):
    with open(path, "rb") as handle:
        data = handle.read()
    if b"\0" in data[:8192]:
        return None
    return data.decode("utf-8", errors="replace")


def scan(root, names, home):
    """Conta analisados, binarios e ausentes (entrada rastreada que nao e
    arquivo: vinculo quebrado, submodulo, arquivo sumido). Ausente NAO
    reprova: e contado e declarado em run(), nunca pulado calado."""
    analysed, binary, absent, findings = 0, 0, 0, []
    for name in names:
        path = os.path.join(root, name)
        if not os.path.isfile(path):
            absent += 1
            continue
        text = read_text(path)
        if text is None:
            binary += 1
            continue
        analysed += 1
        findings.extend((name, number, reason) for number, reason in findings_in_text(text, home))
    return analysed, binary, absent, findings


def run(root):
    tracked = tracked_files(root)
    names, dir_links = split_directory_symlinks(root, tracked)
    if dir_links:
        print(f"check_machine_paths: {dir_links} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    analysed, binary, absent, findings = scan(root, names, own_home())
    for name, number, reason in findings:
        print(f"{name}:{number}: {reason}")
    print(f"check_machine_paths: rastreados={len(tracked)} vinculos_diretorio={dir_links} analisados={analysed} "
          f"binarios={binary} ausentes={absent} achados={len(findings)}")
    if absent:
        print(f"check_machine_paths: {absent} entrada(s) rastreada(s) que nao e(sao) arquivo: contada(s) em ausentes, declarada(s), nao reprova")
    if analysed == 0:
        print("check_machine_paths: varredura vazia reprova (GL-40)", file=sys.stderr)
        return 1
    return 1 if findings else 0


# --- GATE-SYMLINK-ENUMERATION: controles de vinculo simbolico ----------
# Mesma forma dos controles de check_law_prefix.py (bb8ed692): alvo
# relativo ao diretorio do vinculo, tipo declarado (target_is_directory),
# e pulo DECLARADO com contagem quando o SO nao deixa criar vinculo.


def _symlink_or_skip(target, link, is_dir):
    """Cria link -> target com alvo relativo ao diretorio do proprio link.
    Retorna False quando o SO recusa vinculo (sem privilegio): o controle
    vira pulo declarado, nunca silencio."""
    assert os.path.exists(target), "alvo do vinculo nao existe: %s" % target
    rel = os.path.relpath(target, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print("selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: %s)" % exc)
        return False
    return True


def _git_repo_with(tmp, link_name, target_rel, is_dir):
    """Repo temporario com texto.md (pasta pessoal dentro) e, se link_name
    for dado, um vinculo rastreado para target_rel. False = SO sem vinculo."""
    with open(os.path.join(tmp, "texto.md"), "w", encoding="utf-8") as handle:
        handle.write("ver " + "/" + "home" + "/" + "fulano" + "/notas.txt\n")
    os.makedirs(os.path.join(tmp, "dirX"))
    if link_name is not None:
        target = os.path.join(tmp, *target_rel.split("/"))
        if not _symlink_or_skip(target, os.path.join(tmp, link_name), is_dir):
            return False
    subprocess.run(["git", "-C", tmp, "init", "-q"], check=True)
    subprocess.run(["git", "-C", tmp, "add", "--", "."], check=True)
    return True


def selftest_symlink_controls():
    """SYMLINK-DIR (vermelho antes do filtro): vinculo rastreado para
    DIRETORIO sai da varredura e e CONTADO. SYMLINK-ARQUIVO: vinculo para
    arquivo continua lido (o texto dele reprova). QUEBRADO: vinculo sem
    alvo nao e pulado em silencio, e contado como ausente. Retorna None
    quando o SO recusa vinculo (pulo declarado)."""
    with tempfile.TemporaryDirectory() as tmp:
        if not _git_repo_with(tmp, "zz-dlink.md", "dirX", True):
            return None
        names, dir_links = split_directory_symlinks(tmp, tracked_files(tmp))
        if (names, dir_links) != (["texto.md"], 1):
            print("selftest: SYMLINK-DIR FALHOU (esperava ['texto.md'] e 1 vinculo para diretorio "
                  "contado, veio %s)" % ((names, dir_links),), file=sys.stderr)
            return False
    print("selftest: SYMLINK-DIR OK (vinculo para diretorio fora da varredura, contado: 1)")
    with tempfile.TemporaryDirectory() as tmp:
        _git_repo_with(tmp, "alias.md", "texto.md", False)
        names, dir_links = split_directory_symlinks(tmp, tracked_files(tmp))
        analysed, binary, absent, findings = scan(tmp, names, "")
        if (names, dir_links) != (["alias.md", "texto.md"], 0) or analysed != 2 \
                or sorted(f[0] for f in findings) != ["alias.md", "texto.md"]:
            print("selftest: SYMLINK-ARQUIVO FALHOU (esperava alias.md e texto.md lidos, 0 contados, veio "
                  "%s analisados=%d achados=%s)" % ((names, dir_links), analysed, findings), file=sys.stderr)
            return False
    print("selftest: SYMLINK-ARQUIVO OK (vinculo para arquivo continua lido: o texto dele e achado)")
    with tempfile.TemporaryDirectory() as tmp:
        _git_repo_with(tmp, None, "", False)
        try:
            os.symlink("nao_existe.md", os.path.join(tmp, "zz-quebrado.md"))
        except (OSError, NotImplementedError) as exc:
            print("selftest: controle QUEBRADO PULADO (sem privilegio para vinculo simbolico: %s)" % exc)
            return None
        subprocess.run(["git", "-C", tmp, "add", "--", "zz-quebrado.md"], check=True)
        names, dir_links = split_directory_symlinks(tmp, tracked_files(tmp))
        analysed, binary, absent, findings = scan(tmp, names, "")
        if dir_links != 0 or absent != 1:
            print("selftest: QUEBRADO FALHOU (esperava 1 entrada ausente contada, veio "
                  "vinculos=%d ausentes=%d)" % (dir_links, absent), file=sys.stderr)
            return False
    print("selftest: QUEBRADO OK (vinculo sem alvo e contado como ausente, nunca pulado em silencio)")
    return True


# --- CAMINHO REAL (GL-20): o script inteiro, por subprocesso, sobre um repo descartavel.
# Os controles acima chamam so scan() e selftest_symlink_controls(); estes exercitam run(),
# o caminho que o portao executa de verdade. Fora de CHECKS (a contagem de 12 fica).


def _real_tree(tmp, files, links):
    """Repo descartavel: files {caminho: texto}; links [(nome, alvo, e_diretorio)], alvo
    relativo a raiz (pode nao existir: vinculo quebrado). False = SO sem vinculo."""
    for name, text in files.items():
        path = os.path.join(tmp, *name.split("/"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(text)
    for name, target, is_dir in links:
        link = os.path.join(tmp, *name.split("/"))
        rel = os.path.relpath(os.path.join(tmp, *target.split("/")), start=os.path.dirname(link))
        if is_dir:
            # VARREDURA-VAZIA: o alvo do vinculo para diretorio existe em disco e nao e rastreado.
            os.makedirs(os.path.join(tmp, *target.split("/")), exist_ok=True)
        try:
            os.symlink(rel, link, target_is_directory=is_dir)
        except (OSError, NotImplementedError) as exc:
            print("selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: %s)" % exc)
            return False
    subprocess.run(["git", "-C", tmp, "init", "-q"], check=True)
    subprocess.run(["git", "-C", tmp, "add", "--", "."], check=True)
    return True


def selftest_real_run_controls():
    """CAMINHO REAL: `check_machine_paths.py <raiz>` por subprocesso sobre um repo descartavel;
    confere o rc e a LINHA DE RESUMO literal. Retorna None se o SO recusar vinculo (pulo
    declarado), False numa falha, True se todos passam."""
    someone = "/" + "home" + "/" + "fulano" + "/n.txt"
    summary = "check_machine_paths: rastreados=%d vinculos_diretorio=%d analisados=%d binarios=0 ausentes=%d achados=%d"
    cases = [
        ("VINCULO-DIRETORIO", {"texto.md": "ok\n", "dirX/a.md": "ok\n"},
         [("zz-dlink.md", "dirX", True)], 0, summary % (3, 1, 2, 0, 0), ""),
        ("VINCULO-QUEBRADO", {"texto.md": "ok\n"},
         [("zz-quebrado.md", "nao_existe.md", False)], 0, summary % (2, 0, 1, 1, 0), ""),
        ("VINCULO-ARQUIVO", {"texto.md": "ok\n"},
         [("alias.md", "texto.md", False)], 0, summary % (2, 0, 2, 0, 0), ""),
        ("ACHADO-COM-VINCULO", {"texto.md": "ver " + someone + "\n", "dirX/a.md": "ok\n"},
         [("zz-dlink.md", "dirX", True)], 1, summary % (3, 1, 2, 0, 1), ""),
        # VARREDURA-VAZIA (GL-40): o unico rastreado e um vinculo para diretorio, analisados=0,
        # e o guarda de varredura vazia tem de reprovar (rc 1) com a frase literal em stderr.
        ("VARREDURA-VAZIA", {}, [("zz-dlink.md", "dirX", True)], 1, summary % (1, 1, 0, 0, 0),
         "varredura vazia reprova (GL-40)"),
    ]
    for name, files, links, want_rc, want_line, want_err in cases:
        with tempfile.TemporaryDirectory() as tmp:
            if not _real_tree(tmp, files, links):
                return None
            done = subprocess.run([sys.executable, os.path.abspath(__file__), tmp],
                                  capture_output=True, text=True, check=False)
        if done.returncode != want_rc or want_line not in done.stdout.splitlines() \
                or (want_err and want_err not in done.stderr):
            print("selftest: CAMINHO-REAL %s FALHOU (esperava rc %d, a linha '%s' e erro '%s'; veio rc %d e saida %r e erro %r)"
                  % (name, want_rc, want_line, want_err, done.returncode, done.stdout, done.stderr), file=sys.stderr)
            return False
        print("selftest: CAMINHO-REAL %s OK (rc %d, %s)" % (name, want_rc, want_line.split(": ", 1)[1]))
    return True


SYMLINK_GROUP_NAMES = ("selftest_symlink_controls", "selftest_real_run_controls")


def _symlink_groups_to_report(results, is_posix):
    # GATE-SYMLINK-ENUMERATION (PR #187 rodada 4): funcao pura da montagem final dos dois grupos
    # de vinculo. results: valores na ordem de SYMLINK_GROUP_NAMES; True passa, False falha,
    # None e' PULADO. Devolve (rc, linhas). Todos PULADOS num posix reprova; parcial ou
    # nao-posix apenas declara o pulado NOMEADO.
    skipped = [name for name, result in zip(SYMLINK_GROUP_NAMES, results) if result is None]
    if any(result is False for result in results):
        return 1, ["selftest: FALHOU (controle de vinculo falhou; ver a linha acima)"]
    if is_posix and len(skipped) == len(results):
        return 1, ["selftest: REPROVA (TODOS os controles de vinculo PULADOS num Linux: sem prova do GATE-SYMLINK-ENUMERATION)"]
    lines = []
    if skipped:
        lines.append("selftest: controles de vinculo PULADOS (sem privilegio), declarados: " + ", ".join(skipped))
    return 0, lines


def _selftest_symlink_rules_case(results, is_posix):
    # Roda selftest() no seam (symlink_results=...): sem a suite de base, sem vinculo real,
    # sem reentrar em selftest_symlink_rules.
    captured = io.StringIO()
    with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
        rc = selftest(symlink_results=results, is_posix=is_posix)
    return rc, captured.getvalue()


def selftest_symlink_rules():
    # GATE-SYMLINK-ENUMERATION rodada 4: quatro casos simulados da montagem final. Nao entram
    # na contagem "selftest: 12 controles OK" (os controles de vinculo nao sao parte dos 12).
    cases = [
        ("TODOS-PULADOS-POSIX-REPROVA", [None, None], True,
         lambda rc, text: rc == 1 and "REPROVA" in text and "TODOS os controles de vinculo PULADOS" in text),
        ("PARCIAL-PULADO-NOMEADO", [None, True], True,
         lambda rc, text: rc == 0 and "PULADOS" in text and "selftest_symlink_controls" in text),
        ("TODOS-PULADOS-NAO-POSIX-DECLARA", [None, None], False,
         lambda rc, text: rc == 0 and "PULADOS" in text and "REPROVA" not in text),
        ("SEM-PULADO", [True, True], True,
         lambda rc, text: rc == 0 and "PULADO" not in text),
    ]
    ok = True
    for name, results, is_posix, judge in cases:
        rc, text = _selftest_symlink_rules_case(results, is_posix)
        good = judge(rc, text)
        ok = ok and good
        print(f"selftest: SIMBOLICO-{name} {'OK' if good else 'FALHOU'} (rc {rc})")
    return ok


def selftest(symlink_results=None, is_posix=None):
    # Com symlink_results (seam dos controles de regra) a suite de base nao roda.
    real = symlink_results is None
    if real:
        # Every path below is built at run time, so this file never names a home of its own.
        someone = "/" + "home" + "/" + "fulano" + "/notas.txt"
        mac = "/" + "Users" + "/" + "fulana" + "/x"
        injected = "/" + "home" + "/" + "beltrano"
        check("texto limpo passa", findings_in_text("cmake --build build\n", "") == [])
        check("/home/<nome>/ reprova", len(findings_in_text("abre " + someone + "\n", "")) == 1)
        check("/Users/<nome>/ reprova", len(findings_in_text("abre " + mac + "\n", "")) == 1)
        check("os substitutos x, user, usuario e runner passam",
              findings_in_text("/home/x/a /home/user/b /home/usuario/c /home/runner/d\n", "") == [])
        check("a elisao /Users/.../ passa", findings_in_text("C:/Users/.../buildroot e /Users/.../a\n", "") == [])
        check("o espaco reservado /home/<usuario>/ passa", findings_in_text("/home/<usuario>/a\n", "") == [])
        check("a pasta de quem roda reprova, sem caso",
              len(findings_in_text("ver " + injected.upper() + "/a\n", injected)) == 1)
        check("o numero da linha e o certo", findings_in_text("a\nb\n" + someone + "\n", "")[0][0] == 3)
        check("dois achados na mesma linha contam uma vez", len(findings_in_text(someone + " " + mac + "\n", "")) == 1)
        with tempfile.TemporaryDirectory() as tmp:
            with open(os.path.join(tmp, "texto.md"), "w", encoding="utf-8") as handle:
                handle.write("ver " + someone + "\n")
            with open(os.path.join(tmp, "imagem.bin"), "wb") as handle:
                handle.write(b"\0\1" + someone.encode("utf-8"))
            analysed, binary, absent, findings = scan(tmp, ["texto.md", "imagem.bin", "nao_existe.md"], "")
            check("arquivo binario e pulado e contado", (analysed, binary) == (1, 1))
            check("o achado diz o arquivo", findings == [("texto.md", 1, "uma pasta pessoal (/home ou /Users com nome)")])
            check("varredura vazia nao analisa nada", scan(tmp, [], "")[0] == 0)
        symlink_results = [selftest_symlink_controls(), selftest_real_run_controls()]
        rules_ok = selftest_symlink_rules()
    else:
        rules_ok = True
    if is_posix is None:
        is_posix = os.name == "posix"
    rc, lines = _symlink_groups_to_report(symlink_results, is_posix)
    for line in lines:
        print(line, file=sys.stderr if rc else sys.stdout)
    if rc or not rules_ok:
        return 1
    if real:
        print(f"selftest: {len(CHECKS)} controles OK")
    return 0


def main(argv):
    if argv[1:] == ["--selftest"]:
        return selftest()
    if len(argv) != 2:
        print("uso: check_machine_paths.py <raiz_do_repositorio> | --selftest", file=sys.stderr)
        return 2
    return run(argv[1])


if __name__ == "__main__":
    sys.exit(main(sys.argv))
