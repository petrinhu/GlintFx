#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# source_snapshot.py - E2c (VENDOR-PURITY-TRABALHO, TMPDIR-NA-ARVORE): o rascunho de um teste de
# CMake que cai DENTRO da arvore-fonte copia essa arvore para fora dele. Sem isso, o CMake recusa
# um include absoluto dentro da fonte que nao esta dentro do prefixo de instalacao (causa no
# cmExportInstallFileGenerator::CheckInterfaceDirs). Os cenarios dos testes nao mudam: so a fonte.
#
# Uso:
#   source_snapshot.py resolve <fonte> <rascunho>   imprime, na ultima linha de stdout, o caminho
#                                                   a configurar; o relato vai a stderr
#   source_snapshot.py --selftest

import os
import shutil
import subprocess
import sys


class SnapshotError(Exception):
    """A copia nao pode ser feita: a varredura veio vazia, ou algo falhou. Nunca presume vazio."""


def _inside(child, parent):
    """Estritamente dentro: o mesmo caminho nao conta. Os dois ja' vem de realpath."""
    return child != parent and child.startswith(parent.rstrip(os.sep) + os.sep)


def _is_scratch_or_inside(path, real_scratch):
    return path == real_scratch or _inside(path, real_scratch)


def _git_env(real_source):
    """O git nunca sobe para ALEM do pai da fonte: uma fonte de tarball dentro de outro repositorio
    (o clone com TMPDIR dentro, E2c) nao herda a lista do repositorio que a contem."""
    env = dict(os.environ)
    env["GIT_CEILING_DIRECTORIES"] = os.path.dirname(real_source)
    return env


def _git_listing(real_source):
    """O rastreado e o nao rastreado nao ignorado, do git. None quando a fonte NAO e' um repositorio
    seu: o toplevel do git tem de ser a propria fonte. Outro toplevel (fonte de tarball dentro de
    outro repositorio) e' pasta comum, sem git, nunca varredura vazia."""
    env = _git_env(real_source)
    try:
        top = subprocess.run(["git", "-C", real_source, "rev-parse", "--show-toplevel"],
                             capture_output=True, env=env)
        if top.returncode != 0:
            return None
        # fato do ambiente (GATE-ENV-SWEEP, sensibilidade a maiusculas): o git no Windows responde
        # C:/caminho e o realpath responde C:\caminho, e o Windows nao distingue caixa. Por isso os dois
        # lados passam por normcase, que no POSIX nao muda nada. Sem isso, a fonte com git no Windows
        # cairia na varredura por disco (ausencia declarada aqui, nao calada).
        toplevel = os.path.normcase(os.path.realpath(top.stdout.decode("utf-8", "surrogateescape").strip()))
        if toplevel != os.path.normcase(real_source):
            return None
        done = subprocess.run(
            ["git", "-C", real_source, "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
            capture_output=True, env=env,
        )
    except OSError:
        return None
    if done.returncode != 0:
        return None
    return [item for item in done.stdout.decode("utf-8", "surrogateescape").split("\0") if item]


def _walk_listing(real_source, real_scratch):
    """Sem git (fonte de tarball): varre a arvore, sem .git e sem entrar no rascunho. Devolve
    (arquivos, vinculos simbolicos para diretorio): os.walk nao desce neles, e eles sao declarados."""
    listing = []
    dir_links = []
    for dirpath, dirnames, filenames in os.walk(real_source):
        # GATE-SYMLINK-ENUMERATION: os.walk lists a link to a directory among dirnames and never descends
        # into it; it is collected here so the caller counts and declares it.
        dir_links.extend(
            os.path.relpath(os.path.join(dirpath, name), real_source)
            for name in dirnames
            if os.path.islink(os.path.join(dirpath, name))
        )
        dirnames[:] = [
            name for name in dirnames
            if name != ".git"
            and not _is_scratch_or_inside(os.path.realpath(os.path.join(dirpath, name)), real_scratch)
        ]
        for name in filenames:
            listing.append(os.path.relpath(os.path.join(dirpath, name), real_source))
    return listing, dir_links


def resolve_source(source_dir, scratch_dir):
    """(caminho a configurar, arquivos copiados). A fonte fica como esta, a menos que o rascunho
    esteja estritamente dentro dela: so' ai a arvore vai para <rascunho>/source (disco, nao HEAD)."""
    real_source = os.path.realpath(source_dir)
    real_scratch = os.path.realpath(scratch_dir)
    if not _inside(real_scratch, real_source):
        return source_dir, 0
    listing = _git_listing(real_source)
    dir_links = set()
    if listing is None:
        listing, walk_dir_links = _walk_listing(real_source, real_scratch)
        dir_links.update(walk_dir_links)
    destination = os.path.join(scratch_dir, "source")
    copied = 0
    for rel in sorted(set(listing)):
        origin = os.path.join(real_source, rel)
        # GATE-SYMLINK-ENUMERATION: a link to a DIRECTORY is not a file of the snapshot: it is left out,
        # counted and declared below, never dropped silently. A link to a file is copied as before.
        if os.path.islink(origin) and os.path.isdir(origin):
            dir_links.add(rel)
            continue
        if not os.path.isfile(origin):
            continue  # apagado sem commit, ou um caminho que o disco ja' nao tem
        if _is_scratch_or_inside(os.path.realpath(origin), real_scratch):
            continue
        target = os.path.join(destination, rel)
        os.makedirs(os.path.dirname(target), exist_ok=True)
        shutil.copy2(origin, target)
        copied += 1
    if dir_links:
        print(f"source_snapshot.py: {len(dir_links)} vinculo(s) simbolico(s) para diretorio fora da varredura "
              "(nao e arquivo)", file=sys.stderr)
    if copied == 0:
        raise SnapshotError(
            f"varredura vazia: nenhum arquivo para copiar de {real_source} (GODS_LAWS.md GL-40, nunca presumida ok)"
        )
    return destination, copied


def _git(root, *args):
    subprocess.run(["git", "-C", root, *args], check=True, capture_output=True)


def _repo(root):
    os.makedirs(root)
    _git(root, "init", "-q")
    _git(root, "config", "user.email", "selftest@source-snapshot.invalid")
    _git(root, "config", "user.name", "source_snapshot selftest")


def _put(root, rel, text, mode=None):
    path = os.path.join(root, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)
    if mode is not None:
        os.chmod(path, mode)


def _control_git_inside(work):
    """Rascunho dentro de um repositorio: copia o rastreado (do disco, modificado), o nao rastreado
    e nao ignorado, com o modo; NAO copia o ignorado, o apagado sem commit, nem o proprio rascunho."""
    src = os.path.join(work, "fonte-git")
    _repo(src)
    _put(src, "tracked.txt", "versao do commit\n")
    _put(src, "exec.sh", "#!/bin/sh\n", mode=0o755)
    _put(src, "apagado.txt", "sera apagado\n")
    _put(src, ".gitignore", "ignorado.txt\n")
    _git(src, "add", "-A")
    _git(src, "commit", "-q", "-m", "base")
    _put(src, "tracked.txt", "versao do disco, modificada\n")
    _put(src, "novo.txt", "nao rastreado\n")
    _put(src, "ignorado.txt", "ignorado\n")
    os.remove(os.path.join(src, "apagado.txt"))
    scratch = os.path.join(src, "rascunho")
    os.makedirs(scratch)
    _put(scratch, "lixo.txt", "do rascunho\n")
    dst, copied = resolve_source(src, scratch)
    checks = [
        (dst == os.path.join(scratch, "source"), "destino fora do rascunho"),
        (copied == 4, f"esperados 4 arquivos (tracked, exec, novo, .gitignore), vieram {copied}"),
        (_read(dst, "tracked.txt") == "versao do disco, modificada\n", "conteudo do disco, nao o do commit"),
        (os.path.isfile(os.path.join(dst, "novo.txt")), "nao rastreado e nao ignorado deveria ser copiado"),
        (not os.path.exists(os.path.join(dst, "ignorado.txt")), "o ignorado nao devia ser copiado"),
        (not os.path.exists(os.path.join(dst, "apagado.txt")), "o apagado sem commit nao devia ser copiado"),
        (not os.path.exists(os.path.join(dst, "rascunho")), "o rascunho nao pode entrar na copia (recursao)"),
    ]
    if os.name == "nt":
        # Declarado, nunca calado: NTFS nao tem bit de execucao, entao o modo 0o755 nao existe aqui.
        print("source_snapshot.py --selftest: controle bit executavel PULADO neste sistema "
              "(Windows nao tem bit de execucao; o modo e' conferido so em POSIX)")
    else:
        checks.append(((os.stat(os.path.join(dst, "exec.sh")).st_mode & 0o777) == 0o755,
                       "o bit executavel se perdeu"))
    return _verdict("rascunho dentro de repositorio", checks)


def _read(root, rel):
    with open(os.path.join(root, rel), encoding="utf-8") as handle:
        return handle.read()


def _control_nogit_inside(work):
    """Rascunho dentro de uma fonte SEM git (tarball): varre a arvore, sem entrar no rascunho."""
    src = os.path.join(work, "fonte-tarball")
    os.makedirs(os.path.join(src, "sub"))
    _put(src, "a.txt", "a\n")
    _put(src, os.path.join("sub", "b.txt"), "b\n")
    scratch = os.path.join(src, "rascunho")
    os.makedirs(scratch)
    _put(scratch, "lixo.txt", "do rascunho\n")
    dst, copied = resolve_source(src, scratch)
    checks = [
        (copied == 2, f"esperados 2 arquivos, vieram {copied}"),
        (os.path.isfile(os.path.join(dst, "sub", "b.txt")), "o subdiretorio devia ser copiado"),
        (not os.path.exists(os.path.join(dst, "rascunho")), "sem git, o rascunho tambem nao pode entrar"),
    ]
    return _verdict("rascunho dentro de fonte sem git", checks)


def _control_nogit_dentro_de_outro_repo(work):
    """E2c-fix (revisao N3 da E2c): uma fonte SEM .git dentro de OUTRO repositorio git, no mesmo
    sistema de arquivos, e' fonte de tarball, nao de git. O git sobe ate o repositorio externo e,
    com a fonte ignorada por ele, devolveria lista vazia (varredura vazia falsa). A fonte tem de
    ser varrida pelo disco, como sem git."""
    outer = os.path.join(work, "repo-externo")
    _repo(outer)
    _put(outer, ".gitignore", "fonte-sem-git/\n")
    src = os.path.join(outer, "fonte-sem-git")
    os.makedirs(os.path.join(src, "sub"))
    _put(src, "a.txt", "a\n")
    _put(src, os.path.join("sub", "b.txt"), "b\n")
    scratch = os.path.join(src, "rascunho")
    os.makedirs(scratch)
    _put(scratch, "lixo.txt", "do rascunho\n")
    try:
        dst, copied = resolve_source(src, scratch)
    except SnapshotError as error:
        return _verdict("fonte sem git dentro de outro repositorio",
                        [(False, f"varredura vazia falsa, o git do repositorio externo respondeu: {error}")])
    checks = [
        (copied == 2, f"fonte sem .git dentro de outro repo: esperados 2 arquivos, vieram {copied}"),
        (os.path.isfile(os.path.join(dst, "sub", "b.txt")), "o subdiretorio devia ser copiado"),
        (not os.path.exists(os.path.join(dst, "rascunho")), "o rascunho nao pode entrar na copia"),
    ]
    return _verdict("fonte sem git dentro de outro repositorio", checks)


def _control_outside(work):
    """Rascunho fora da fonte: devolve a original, sem copiar nada."""
    src = os.path.join(work, "fonte-fora")
    _repo(src)
    _put(src, "x.txt", "x\n")
    _git(src, "add", "-A")
    _git(src, "commit", "-q", "-m", "base")
    scratch = os.path.join(work, "rascunho-fora")
    os.makedirs(scratch)
    path, copied = resolve_source(src, scratch)
    checks = [
        (os.path.realpath(path) == os.path.realpath(src), "fora da fonte devia devolver a original"),
        (copied == 0, "fora da fonte nao se copia nada"),
    ]
    return _verdict("rascunho fora da fonte", checks)


def _control_empty(work):
    """Varredura vazia (so o rascunho dentro da fonte): recusa, nunca presume copia vazia-e-ok."""
    src = os.path.join(work, "fonte-vazia")
    _repo(src)
    scratch = os.path.join(src, "rascunho")
    os.makedirs(scratch)
    _put(scratch, "so.txt", "so do rascunho\n")
    try:
        resolve_source(src, scratch)
    except SnapshotError:
        return _verdict("varredura vazia recusada", [(True, "")])
    return _verdict("varredura vazia recusada", [(False, "uma varredura vazia devia ser recusada")])


# GATE-SYMLINK-ENUMERATION: a symbolic link to a DIRECTORY is not a file of the snapshot. It is not
# copied, and it is counted and declared on stderr, never dropped silently (the walk fallback too).
# A link to a FILE is copied as before. A control returns None when the platform refuses symbolic
# links (declared, skipped); skipping every link control on POSIX fails selftest().
DIR_LINK_DECLARED = "1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"


def _link_or_skip(src, rel, target_rel, is_dir):
    link = os.path.join(src, rel)
    os.makedirs(os.path.dirname(link), exist_ok=True)
    relative = os.path.relpath(os.path.join(src, target_rel), start=os.path.dirname(link))
    try:
        os.symlink(relative, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print(f"source_snapshot.py --selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: {exc})")
        return False
    return True


def _resolve_capturing_stderr(src, scratch):
    import contextlib
    import io

    err = io.StringIO()
    with contextlib.redirect_stderr(err):
        dst, copied = resolve_source(src, scratch)
    return dst, copied, err.getvalue()


def _control_symlink_dir_git(work):
    src = os.path.join(work, "fonte-vinculo-dir-git")
    _repo(src)
    _put(src, os.path.join("sub", "a.txt"), "a\n")
    if not _link_or_skip(src, "zz-dlink", "sub", True):
        return None
    _git(src, "add", "-A")
    _git(src, "commit", "-q", "-m", "base")
    scratch = os.path.join(src, "rascunho")
    os.makedirs(scratch)
    _put(scratch, "lixo.txt", "do rascunho\n")
    dst, copied, err = _resolve_capturing_stderr(src, scratch)
    checks = [
        (copied == 1, f"esperado 1 arquivo (sub/a.txt), vieram {copied}"),
        (os.path.isfile(os.path.join(dst, "sub", "a.txt")), "o arquivo dentro do diretorio devia ser copiado"),
        (not os.path.lexists(os.path.join(dst, "zz-dlink")), "o vinculo para diretorio nao devia ser copiado"),
        (not os.path.exists(os.path.join(dst, "rascunho")), "o rascunho nao pode entrar na copia"),
        (DIR_LINK_DECLARED in err, "a saida devia declarar o vinculo para diretorio, contado"),
    ]
    return _verdict("SYMLINK-DIR git", checks)


def _control_symlink_dir_nogit(work):
    src = os.path.join(work, "fonte-vinculo-dir-tarball")
    os.makedirs(os.path.join(src, "sub"))
    _put(src, os.path.join("sub", "b.txt"), "b\n")
    if not _link_or_skip(src, "zz-dlink", "sub", True):
        return None
    scratch = os.path.join(src, "rascunho")
    os.makedirs(scratch)
    _put(scratch, "lixo.txt", "do rascunho\n")
    dst, copied, err = _resolve_capturing_stderr(src, scratch)
    checks = [
        (copied == 1, f"sem git, esperado 1 arquivo (sub/b.txt), vieram {copied}"),
        (os.path.isfile(os.path.join(dst, "sub", "b.txt")), "sem git, o subdiretorio devia ser copiado"),
        (not os.path.lexists(os.path.join(dst, "zz-dlink")), "sem git, o vinculo para diretorio nao devia ser copiado"),
        (DIR_LINK_DECLARED in err, "sem git, a saida devia declarar o vinculo para diretorio, contado"),
    ]
    return _verdict("SYMLINK-DIR sem git", checks)


def _control_symlink_file_git(work):
    src = os.path.join(work, "fonte-vinculo-arquivo-git")
    _repo(src)
    _put(src, "a.txt", "a\n")
    if not _link_or_skip(src, "zz-flink", "a.txt", False):
        return None
    _git(src, "add", "-A")
    _git(src, "commit", "-q", "-m", "base")
    scratch = os.path.join(src, "rascunho")
    os.makedirs(scratch)
    dst, copied, err = _resolve_capturing_stderr(src, scratch)
    checks = [
        (copied == 2, f"vinculo para arquivo continua copiado: esperados 2 (a.txt e zz-flink), vieram {copied}"),
        (os.path.isfile(os.path.join(dst, "zz-flink")) and _read(dst, "zz-flink") == "a\n",
         "o vinculo para arquivo devia ser copiado com o conteudo do alvo"),
        (DIR_LINK_DECLARED not in err and "vinculo(s) simbolico(s) para diretorio" not in err,
         "vinculo para arquivo nao devia ser declarado como de diretorio"),
    ]
    return _verdict("SYMLINK-ARQUIVO git", checks)


def _verdict(name, checks):
    falhas = [motivo for ok, motivo in checks if not ok]
    if falhas:
        for motivo in falhas:
            print(f"source_snapshot.py --selftest: controle {name} FALHOU: {motivo}", file=sys.stderr)
        return False
    print(f"source_snapshot.py --selftest: controle {name} OK")
    return True


def selftest():
    _selftest_entry_guard_control()
    import tempfile

    work = tempfile.mkdtemp(prefix="glintfx-source-snapshot-", dir=os.environ.get("TMPDIR") or None)
    try:
        controls = [
            _control_git_inside(work),
            _control_nogit_inside(work),
            _control_nogit_dentro_de_outro_repo(work),
            _control_outside(work),
            _control_empty(work),
        ]
        symlink_controls = [
            _control_symlink_dir_git(work),
            _control_symlink_dir_nogit(work),
            _control_symlink_file_git(work),
        ]
    finally:
        shutil.rmtree(work, ignore_errors=True)
    if all(c is None for c in symlink_controls) and os.name == "posix":
        print("source_snapshot.py --selftest: vinculos PULADOS num POSIX (reprova: sem prova do GATE-SYMLINK-ENUMERATION)",
              file=sys.stderr)
        return 1
    controls += [c for c in symlink_controls if c is not None]
    if not all(controls):
        print("source_snapshot.py --selftest: FALHOU (ver acima)", file=sys.stderr)
        return 1
    print(f"source_snapshot.py --selftest: os {len(controls)} controles OK")
    return 0


def main(argv):
    if argv[1:] == ["--selftest"]:
        return selftest()
    if len(argv) == 4 and argv[1] == "resolve":
        try:
            path, copied = resolve_source(argv[2], argv[3])
        except SnapshotError as error:
            print(f"source_snapshot.py: {error}", file=sys.stderr)
            return 1
        if copied:
            print(f"fonte: copiada para {path} ({copied} arquivos; o rascunho esta dentro da arvore-fonte)",
                  file=sys.stderr)
        else:
            print(f"fonte: original {path}", file=sys.stderr)
        print(path)
        return 0
    print("uso: source_snapshot.py resolve <fonte> <rascunho> | --selftest", file=sys.stderr)
    return 2


# Set to True only by _selftest_entry_guard_control(), once its cases pass, as the first
# statement of the selftest entry. _check_selftest_ran() reads it after main() returns.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv))
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''

_GUARD_MESSAGE = ("source_snapshot.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
                  "ou o controle GUARDA DA ENTRADA não foi chamado no início do selftest)")


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest entry must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(_GUARD_MESSAGE, file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on the normal exit and on the SystemExit handler; (2) the selftest
    entry calls the control as its first statement."""
    import ast

    with open(__file__, encoding="utf-8") as own:
        tree = ast.parse(own.read())
    expected = ast.parse(_MAIN_BLOCK_SOURCE).body[0]
    same_test = [node for node in tree.body
                 if isinstance(node, ast.If) and ast.dump(node.test) == ast.dump(expected.test)]
    if len(same_test) != 1:
        return f"o __main__ tem {len(same_test)} blocos, esperado 1"
    if ast.dump(same_test[0]) != ast.dump(expected):
        return "o bloco __main__ não é o esperado: a guarda falta ou não é chamada como instrução direta em todos os ramos"
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest"]
    if len(entries) != 1 or not entries[0].body:
        return "a entrada do selftest está ausente ou vazia"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "a entrada do selftest não chama o controle GUARDA DA ENTRADA como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases
    below, and the wiring of this file is the expected one. Exits 1 naming the control."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["source_snapshot.py", "--selftest"], False, 1, _GUARD_MESSAGE + "\n"),
        ("rodou", ["source_snapshot.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["source_snapshot.py"], False, None, ""),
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
    if failure is None and "GUARDA DA ENTRADA" not in _GUARD_MESSAGE:
        failure = "a mensagem da guarda não nomeia o controle GUARDA DA ENTRADA"
    if failure is None:
        failure = _wiring_mismatch()
    if failure:
        print(f"source_snapshot.py --selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"source_snapshot.py --selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")



if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv))
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
