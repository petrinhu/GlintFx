# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# examples_pass_codemodel.py - DEMO-1 D1-fix-c (D-W8-101): the model check of
# the examples pass. It reads the File API codemodel-v2 that a configure leaves
# in <build>/.cmake/api/v1/reply/ (the CMake's own model, independent of the
# pass's walk and of the generator) and answers, for one planta, three
# questions about every EXECUTABLE declared under plantas/<p>/examples/:
#   - is it there (the count the driver compares with the expected sum);
#   - did it get the compile options of the reference target (the tokens of
#     the reference must all be among the tokens of the target);
#   - does its artifact sit under examples/bin/ (the output directory).
#
# CALIBRATION, on every read (the ruler must tell the two apart): the
# reference must carry tokens; the untreated target must NOT contain all of
# them; the untreated artifact must NOT sit under examples/bin/. A failed
# calibration is reported as problems, and the driver refuses the run.
#
# Standard library only (GODS_LAWS.md GL-07). No --selftest of its own (nothing
# registers one): its controls, selftest_codemodel_links(), run from
# check_examples_pass.main, which examples_pass_test already runs (GATE-SYMLINK-
# ENUMERATION). The reference and untreated targets are its calibration fixtures.
#
# Facts this module relies on, measured in DEMO-1 D1-fix-c passo 0 (probe,
# CMake 4.3, Ninja): paths.source of a target is RELATIVE to the top-level
# source directory of the codemodel ("plantas/ok/examples/foo", "." for the
# project's own targets); artifacts[0].path is RELATIVE to the build dir;
# the compile tokens come from compileGroups[].compileCommandFragments, and
# the standard from compileGroups[].languageStandard.standard.

import contextlib
import errno
import glob
import io
import json
import os
import subprocess
import sys
import tempfile

REFERENCE_NAME = "glintfx_examples_pass_reference"
UNTREATED_NAME = "glintfx_examples_pass_untreated"
BIN_PREFIX = "examples/bin/"


class CodemodelError(Exception):
    """The model could not be read: the driver reports it as a planta motive."""


def reply_dir(build_dir):
    return os.path.join(build_dir, ".cmake", "api", "v1", "reply")


def load_json(path):
    with open(path, encoding="utf-8") as handle:
        return json.load(handle)


def split_directory_links(paths):
    """GATE-SYMLINK-ENUMERATION: um vinculo simbolico para DIRETORIO nao e indice: sai da varredura
    sem ser aberto (abrir daria IsADirectoryError). Devolve (caminhos sem eles, quantos sairam)."""
    dir_links = {p for p in paths if os.path.islink(p) and os.path.isdir(p)}
    return [p for p in paths if p not in dir_links], len(dir_links)


def codemodel_path(build_dir):
    """The codemodel reply, located through reply/index-*.json."""
    directory = reply_dir(build_dir)
    indexes, dir_links = split_directory_links(sorted(glob.glob(os.path.join(directory, "index-*.json"))))
    if dir_links:
        print(f"examples_pass_codemodel: {dir_links} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    if not indexes:
        raise CodemodelError("reply/index-*.json ausente em " + directory)
    entry = load_json(indexes[-1]).get("reply", {}).get("codemodel-v2")
    if not entry:
        raise CodemodelError("codemodel-v2 ausente no index de " + directory)
    return os.path.join(directory, entry["jsonFile"])


def compile_tokens(raw_target):
    """Every compile token of the CXX groups: fragments split by space, plus std:<n>."""
    tokens = set()
    for group in raw_target.get("compileGroups", []):
        if group.get("language") != "CXX":
            continue
        for fragment in group.get("compileCommandFragments", []):
            tokens.update(fragment.get("fragment", "").split())
        standard = (group.get("languageStandard") or {}).get("standard")
        if standard:
            tokens.add("std:" + str(standard))
    return frozenset(tokens)


def describe_target(raw_target):
    artifacts = raw_target.get("artifacts") or []
    return {
        "name": raw_target["name"],
        "type": raw_target.get("type", ""),
        "source": raw_target.get("paths", {}).get("source", "."),
        "artifact": artifacts[0]["path"] if artifacts else "",
        "tokens": compile_tokens(raw_target),
    }


def read_model(build_dir):
    """Returns (top_source, targets) from the codemodel of one configure."""
    model = load_json(codemodel_path(build_dir))
    top_source = model["paths"]["source"]
    configurations = model.get("configurations") or []
    if not configurations:
        raise CodemodelError("codemodel sem configuracao")
    targets = []
    for reference in configurations[0].get("targets", []):
        raw = load_json(os.path.join(reply_dir(build_dir), reference["jsonFile"]))
        targets.append(describe_target(raw))
    return top_source, targets


def absolute_source(top_source, target):
    return os.path.normpath(os.path.join(top_source, target["source"]))


def is_under(path, directory):
    """Separator-bounded: /x/examples2 is NOT under /x/examples."""
    return path == directory or path.startswith(directory + os.sep)


def named(targets, name):
    matches = [target for target in targets if target["name"] == name]
    if len(matches) != 1:
        raise CodemodelError("alvo %s aparece %d vez(es), esperado 1" % (name, len(matches)))
    return matches[0]


def calibration_problems(targets):
    """The ruler's own checks. Empty list means the ruler tells the two apart."""
    problems = []
    reference = named(targets, REFERENCE_NAME)
    untreated = named(targets, UNTREATED_NAME)
    if not reference["tokens"]:
        problems.append("referencia sem tokens de opcao: a regua nao mede nada")
    elif reference["tokens"] <= untreated["tokens"]:
        problems.append("untreated contem todos os tokens da referencia: a regua nao distingue")
    if untreated["artifact"].startswith(BIN_PREFIX):
        problems.append("untreated caiu em examples/bin/: a regua nao distingue a saida")
    return problems


def target_problems(target, reference_tokens):
    """What an example executable lacks. Empty list means it was treated."""
    problems = []
    missing = sorted(reference_tokens - target["tokens"])
    if missing:
        problems.append("alvo %s sem opcoes da referencia: %s" % (target["name"], " ".join(missing)))
    if not target["artifact"].startswith(BIN_PREFIX):
        problems.append("alvo %s com artefato fora de examples/bin/: %s"
                        % (target["name"], target["artifact"] or "(vazio)"))
    return problems


def check_model(build_dir, planta_examples_dir):
    """Reads one configure and answers the model questions for one planta.

    Returns a dict:
      executables: names of the EXECUTABLE targets under planta_examples_dir;
      treated:     how many of them passed the option and output checks;
      problems:    one line per example target that failed (its own planta);
      calibration: the ruler's problems (global, not one planta's).
    """
    top_source, targets = read_model(build_dir)
    reference = named(targets, REFERENCE_NAME)
    examples = [
        target for target in targets
        if target["type"] == "EXECUTABLE"
        and is_under(absolute_source(top_source, target), planta_examples_dir)
    ]
    problems = []
    treated = 0
    for target in examples:
        found = target_problems(target, reference["tokens"])
        if found:
            problems.extend(found)
        else:
            treated += 1
    return {
        "executables": [target["name"] for target in examples],
        "treated": treated,
        "problems": problems,
        "calibration": calibration_problems(targets),
    }


# --- GATE-SYMLINK-ENUMERATION (GL-40): controles do vinculo simbolico no modelo ----
# Os controles montam um reply/ com um indice que e' vinculo para DIRETORIO e outro que e' vinculo
# para ARQUIVO, e rodam codemodel_path de verdade. Quando o SO RECUSA criar o vinculo, o controle se
# declara PULADO (sentinela SELFTEST_SKIPPED, nunca True). So reprova se TODOS os controles de
# vinculo pularem num posix (SELFTEST-PULO-ENGOLE-VERDE, GL-40).
SELFTEST_SKIPPED = object()
# SO REAL, capturado no import (antes de qualquer politica de teste): o controle ERRNO-NAO-RECUSA
# empilha os seus erros sobre ele, nunca sobre a politica de outro controle.
_SYMLINK_REAL = os.symlink
_CODEMODEL_FILE = "codemodel-v2-zz.json"


# Recusa do SO (GATE-SYMLINK-ENUMERATION, rodada 4): so' estes errnos e NotImplementedError pulam.
# Qualquer outro OSError (ENOSPC, EIO, EROFS, EEXIST, ELOOP, ENAMETOOLONG, EMFILE, ENOENT, sem errno)
# NAO e recusa: reprova nomeado.
_ERRNOS_RECUSA_DO_SO = frozenset(
    e for e in (errno.EPERM, errno.EACCES, getattr(errno, "ENOSYS", None), getattr(errno, "ENOTSUP", None),
                getattr(errno, "EOPNOTSUPP", None)) if e is not None)


def _e_recusa_do_so(exc):
    if isinstance(exc, NotImplementedError):
        return True
    return isinstance(exc, OSError) and exc.errno in _ERRNOS_RECUSA_DO_SO


def _nome_errno(exc):
    if not isinstance(exc, OSError) or exc.errno is None:
        return "sem errno"
    return errno.errorcode.get(exc.errno, str(exc.errno))


def _symlink_ou_pulo(alvo, link, is_dir):
    """True: vinculo criado. SELFTEST_SKIPPED: o SO recusou (errno estreito). False: erro que nao e
    recusa, FALHOU nomeado aqui (quem chama propaga o False e o controle reprova)."""
    rel = os.path.relpath(alvo, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        if _e_recusa_do_so(exc):
            return SELFTEST_SKIPPED
        print(f"selftest: controle de vinculo FALHOU (erro do SO que nao e recusa, errno={_nome_errno(exc)}: {exc!r}; "
              f"so EPERM, EACCES, ENOSYS, ENOTSUP, EOPNOTSUPP e NotImplementedError pulam)", file=sys.stderr)
        return False
    return True


def _reply_com_indices(tmp, indice_arquivo, indice_dir_link):
    """Monta um build com reply/: indice_arquivo (vinculo para arquivo ou arquivo real) e, se
    indice_dir_link, index-zz.json como vinculo para DIRETORIO (ordenado por ultimo: e' o escolhido)."""
    build = os.path.join(tmp, "build")
    reply = os.path.join(build, ".cmake", "api", "v1", "reply")
    os.makedirs(reply)
    real = os.path.join(tmp, "index-real.json")
    with open(real, "w", encoding="utf-8") as handle:
        json.dump({"reply": {"codemodel-v2": {"jsonFile": _CODEMODEL_FILE}}}, handle)
    if indice_arquivo == "arquivo-real":
        os.replace(real, os.path.join(reply, "index-a.json"))
    elif indice_arquivo == "arquivo-vinculo":
        estado = _symlink_ou_pulo(real, os.path.join(reply, "index-a.json"), False)
        if estado is not True:
            return estado
    if indice_dir_link:
        alvo_dir = os.path.join(tmp, "alvo-dir")
        os.makedirs(alvo_dir, exist_ok=True)
        estado = _symlink_ou_pulo(alvo_dir, os.path.join(reply, "index-zz.json"), True)
        if estado is not True:
            return estado
    return build


def _selftest_dir_link():
    with tempfile.TemporaryDirectory(dir=_tmp_selftest()) as tmp:
        build = _reply_com_indices(tmp, "arquivo-real", indice_dir_link=True)
        if not isinstance(build, str):
            return build
        buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(buf):
                achado = codemodel_path(build)
        except (OSError, CodemodelError) as exc:
            print(f"selftest: controle SYMLINK-DIR FALHOU (indice para diretorio deve ser pulado, nunca aberto: {exc!r})", file=sys.stderr)
            return False
    declarado = "1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)" in buf.getvalue()
    ok = achado.endswith(_CODEMODEL_FILE) and declarado
    print(f"selftest: controle SYMLINK-DIR {'OK' if ok else 'FALHOU'} (indice para diretorio fora da varredura, contado e declarado)")
    return ok


def _selftest_file_link():
    with tempfile.TemporaryDirectory(dir=_tmp_selftest()) as tmp:
        build = _reply_com_indices(tmp, "arquivo-vinculo", indice_dir_link=False)
        if not isinstance(build, str):
            return build
        try:
            achado = codemodel_path(build)
        except (OSError, CodemodelError) as exc:
            print(f"selftest: controle SYMLINK-ARQUIVO FALHOU (indice para arquivo deve continuar lido: {exc!r})", file=sys.stderr)
            return False
    ok = achado.endswith(_CODEMODEL_FILE)
    print(f"selftest: controle SYMLINK-ARQUIVO {'OK' if ok else 'FALHOU'} (indice para arquivo continua lido)")
    return ok


def _selftest_refusal_declares_skip():
    # SYMLINK-RECUSADO: com o SO recusando vinculo, o controle de diretorio tem de devolver o
    # sentinela PULADO (nunca True).
    saved = os.symlink

    def recusa(*_args, **_kwargs):
        raise OSError(errno.EPERM, "vinculo recusado pelo SO (controle simulado)")

    os.symlink = recusa
    try:
        resultado = _selftest_dir_link()
    finally:
        os.symlink = saved
    ok = resultado is SELFTEST_SKIPPED
    print(f"selftest: controle SYMLINK-RECUSADO {'OK' if ok else 'FALHOU'} (o SO que recusa vinculo declara PULADO, nunca True)")
    return ok


def _selftest_nome_filtro(kind):
    """kind 'quebrado': index-zz.json e' vinculo QUEBRADO; 'dir-real': index-zz.json e' DIRETORIO
    real. Ambos tem nome de filtro (index-*.json) e sao o ULTIMO (o escolhido). A main NAO os pula:
    codemodel_path quebra com OSError. O controle exige a mesma quebra."""
    with tempfile.TemporaryDirectory(dir=_tmp_selftest()) as tmp:
        build = os.path.join(tmp, "build")
        reply = os.path.join(build, ".cmake", "api", "v1", "reply")
        os.makedirs(reply)
        with open(os.path.join(reply, "index-a.json"), "w", encoding="utf-8") as handle:
            json.dump({"reply": {"codemodel-v2": {"jsonFile": _CODEMODEL_FILE}}}, handle)
        zz = os.path.join(reply, "index-zz.json")
        if kind == "quebrado":
            estado = _symlink_ou_pulo(os.path.join(tmp, "zz-nao-existe.json"), zz, False)
            if estado is not True:
                return estado
        else:
            os.makedirs(zz)
        try:
            codemodel_path(build)
        except OSError:
            return True
        return False


def _selftest_quebrado_link():
    r = _selftest_nome_filtro("quebrado")
    if r is SELFTEST_SKIPPED:
        print("selftest: SYMLINK-QUEBRADO-NOME PULADO (o SO recusou vinculo simbolico; declarado)")
    else:
        print(f"selftest: SYMLINK-QUEBRADO-NOME {'OK' if r else 'FALHOU'} (indice quebrado com nome de filtro quebra alto, como na main, nunca some calado)")
    return r


def _selftest_dir_real():
    r = _selftest_nome_filtro("dir-real")
    print(f"selftest: DIR-REAL-NOME {'OK' if r else 'FALHOU'} (indice DIRETORIO real com nome de filtro quebra alto, como na main, nunca some calado)")
    return r


def vinculos_veredito(sym):
    """O unico veredito de vinculo: (falhou, pulados). Falha so' se TODOS pularem num posix."""
    pulados = sum(1 for c in sym if c is SELFTEST_SKIPPED)
    falhou = pulados == len(sym) and os.name == "posix"
    if falhou:
        print("selftest: VINCULO-RECUSADO-NUM-POSIX FALHOU (todos os controles de vinculo pulados num posix)", file=sys.stderr)
    return falhou, pulados


# Teto do subprocesso 'python -I' (GL-09): estouro vira FALHA nomeada, nunca traceback.
_TIMEOUT_FILHO_S = 60
GUARDA_FILHO = "EXAMPLES_PASS_CODEMODEL_RECUSA_TOTAL_FILHO"
CODIGO_FILHO = """
import errno, importlib.util, os, sys
spec = importlib.util.spec_from_file_location("alvo_recusa_total", sys.argv[1])
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


class _OsProxy:
    name = "posix"

    def __getattr__(self, nome):
        return getattr(os, nome)

    def symlink(self, *args, **kwargs):
        raise OSError(errno.EPERM, "recusa total do SO (controle injetado)")


m.os = _OsProxy()
sym = [m._selftest_dir_link(), m._selftest_file_link(), m._selftest_quebrado_link()]
falhou, pulados = m.vinculos_veredito(sym)
print("CM_PULADOS_RECUSA_TOTAL=" + str(pulados))
sys.exit(1 if falhou else 0)
"""


def _selftest_recusa_total_veredito():
    # RECUSA-TOTAL-VEREDITO: o unico ramo que reprova por vinculo roda de verdade num 'python -I'
    # com os.symlink recusado e os.name posix: exige rc 1, a linha VINCULO-RECUSADO-NUM-POSIX e 3 pulados.
    if os.environ.get(GUARDA_FILHO) is not None:
        print(f"selftest: RECUSA-TOTAL-VEREDITO FALHOU ({GUARDA_FILHO} herdada: recursao barrada, o controle nao pode virar OK calado)")
        return False
    if os.name != "posix":
        print("selftest: RECUSA-TOTAL-VEREDITO PULADO (fora do posix o veredito nao reprova: declarado)")
        return SELFTEST_SKIPPED
    with tempfile.TemporaryDirectory(prefix="codemodel-recusa-total-", dir=_tmp_selftest()) as tmp:
        env = {"TMPDIR": tmp, GUARDA_FILHO: "1", "PATH": os.environ.get("PATH", "")}
        if os.environ.get("SYSTEMROOT"):
            env["SYSTEMROOT"] = os.environ["SYSTEMROOT"]
        try:
            r = subprocess.run([sys.executable, "-I", "-c", CODIGO_FILHO, os.path.abspath(__file__)],
                               capture_output=True, text=True, encoding="utf-8", errors="replace",
                               env=env, check=False, timeout=_TIMEOUT_FILHO_S)
        except subprocess.TimeoutExpired:
            print(f"selftest: RECUSA-TOTAL-VEREDITO FALHOU (TIMEOUT: o filho passou de {_TIMEOUT_FILHO_S} s)", file=sys.stderr)
            return False
    saida = r.stdout + r.stderr
    marcas = [l for l in saida.splitlines() if l.startswith("CM_PULADOS_RECUSA_TOTAL=")]
    ok = r.returncode == 1 and "VINCULO-RECUSADO-NUM-POSIX" in saida and marcas == ["CM_PULADOS_RECUSA_TOTAL=3"]
    print(f"selftest: RECUSA-TOTAL-VEREDITO {'OK' if ok else 'FALHOU'} (subprocesso com os.symlink recusado e posix: rc={r.returncode}, pulados={marcas})")
    if not ok:
        print(saida, file=sys.stderr)
    return ok


def _tmp_selftest():
    """TMPDIR do selftest (GL-09: nada em /tmp). None cai no padrao do sistema so' quando TMPDIR nao
    esta definido; TMPDIR definido e inutilizavel e' reprovado nomeado em selftest_codemodel_links."""
    return os.environ.get("TMPDIR") or None


def _tmpdir_utilizavel():
    t = os.environ.get("TMPDIR")
    return (not t) or (os.path.isdir(t) and os.access(t, os.W_OK))


def _selftest_timeout_nomeado():
    # TIMEOUT-NOMEADO: o subprocesso do controle de recusa total leva timeout=; estouro vira FALHA
    # nomeada. Espiao no subprocess.run grava o kwarg e estoura; sem o kwarg, reprova nomeado.
    if os.name != "posix":
        print("selftest: TIMEOUT-NOMEADO PULADO (fora do posix o veredito nao chama o filho: declarado)")
        return SELFTEST_SKIPPED
    registro = {}
    real_run = subprocess.run

    def espiao(*_a, **kw):
        registro["timeout"] = kw.get("timeout")
        raise subprocess.TimeoutExpired(cmd="espiao", timeout=kw.get("timeout") or 0)

    buf = io.StringIO()
    subprocess.run = espiao
    try:
        with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
            resultado = _selftest_recusa_total_veredito()
    finally:
        subprocess.run = real_run
    ok = resultado is False and "TIMEOUT" in buf.getvalue() and registro.get("timeout") == _TIMEOUT_FILHO_S
    print(f"selftest: TIMEOUT-NOMEADO {'OK' if ok else 'FALHOU'} (subprocesso do veredito com timeout={registro.get('timeout')!r}; estouro vira FALHA nomeada)")
    return ok


def _selftest_guarda_recursao():
    # RECUSA-TOTAL-GUARDA: com a variavel herdada, o veredito falha nomeado, nunca OK calado.
    anterior = os.environ.get(GUARDA_FILHO)
    os.environ[GUARDA_FILHO] = "1"
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
            resultado = _selftest_recusa_total_veredito()
    finally:
        if anterior is None:
            os.environ.pop(GUARDA_FILHO, None)
        else:
            os.environ[GUARDA_FILHO] = anterior
    ok = resultado is False and "recursao barrada" in buf.getvalue()
    print(f"selftest: RECUSA-TOTAL-GUARDA {'OK' if ok else 'FALHOU'} (variavel herdada: o controle falha nomeado, nunca vira OK calado)")
    return ok


def _politica_errno(quando):
    """os.symlink que falha com o erro de quando(n), n = numero da chamada (1-based): errno int, -1 =
    OSError sem errno, -2 = NotImplementedError, None = chamada real."""
    real = _SYMLINK_REAL
    n = [0]

    def falso(src, dst, target_is_directory=False, **_kw):
        n[0] += 1
        e = quando(n[0])
        if e is None:
            return real(src, dst, target_is_directory=target_is_directory)
        if e == -1:
            raise OSError("erro sem errno (controle)")
        if e == -2:
            raise NotImplementedError("sem suporte (controle)")
        raise OSError(e, os.strerror(e))

    return falso


_ERRNO_CASOS = [
    ("ENOSPC em todas", lambda n: errno.ENOSPC, "ENOSPC", [False, False, False]),
    ("ENOSPC so na 3a", lambda n: errno.ENOSPC if n == 3 else None, "ENOSPC", [True, True, False]),
    ("ENOSPC a partir da 2a", lambda n: errno.ENOSPC if n >= 2 else None, "ENOSPC", [True, False, False]),
    ("EIO em todas", lambda n: errno.EIO, "EIO", [False, False, False]),
    ("OSError sem errno", lambda n: -1, "sem errno", [False, False, False]),
    ("NotImplementedError (recusa)", lambda n: -2, None, [SELFTEST_SKIPPED] * 3),
    ("EPERM em todas (recusa do SO)", lambda n: errno.EPERM, None, [SELFTEST_SKIPPED] * 3),
]


def _selftest_errno_nao_recusa():
    # ERRNO-NAO-RECUSA (GATE-SYMLINK-ENUMERATION, rodada 4): so' errno de recusa do SO pula. Qualquer
    # outro erro reprova NOMEADO, com o errno no texto, em qualquer chamada; nunca vira PULADO.
    ok_total = True
    relatorio = []
    with tempfile.TemporaryDirectory(dir=_tmp_selftest()) as tmp:
        cmake_dir = os.path.join(tmp, "cmake")
        os.makedirs(cmake_dir)
        alvo = os.path.join(tmp, "zz-alvo.txt")
        with open(alvo, "w", encoding="utf-8") as handle:
            handle.write("x\n")
        real = os.symlink
        for ci, (nome, quando, marca, esperado) in enumerate(_ERRNO_CASOS):
            os.symlink = _politica_errno(quando)
            buf = io.StringIO()
            try:
                with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
                    obtido = [_symlink_ou_pulo(alvo, os.path.join(cmake_dir, f"zz-{ci}-{i}.link"), False) for i in range(3)]
            finally:
                os.symlink = real
            ok = obtido == esperado and (marca is None or marca in buf.getvalue())
            ok_total = ok_total and ok
            relatorio.append(f"{nome}: {'ok' if ok else 'FALHOU obtido=' + repr([x if x is not SELFTEST_SKIPPED else 'PULADO' for x in obtido])}")
    print(f"selftest: ERRNO-NAO-RECUSA {'OK' if ok_total else 'FALHOU'} ({'; '.join(relatorio)})")
    return ok_total


def selftest_codemodel_links():
    """Devolve True quando os controles passam. Pulo declarado (SELFTEST_SKIPPED) nunca reprova;
    so' o veredito 'todos pulam num posix' reprova. Nada aqui devolve True por sentinela."""
    if not _tmpdir_utilizavel():
        print(f"selftest: FALHOU - TMPDIR inutilizavel ({os.environ.get('TMPDIR')!r} nao e diretorio gravavel): os controles nao rodam (GL-09)", file=sys.stderr)
        return False
    sym = [_selftest_dir_link(), _selftest_file_link(), _selftest_quebrado_link()]
    falhou, _ = vinculos_veredito(sym)
    resultados = [c for c in sym if c is not SELFTEST_SKIPPED]
    resultados += [
        _selftest_dir_real(),
        _selftest_refusal_declares_skip(),
        _selftest_recusa_total_veredito(),
        _selftest_errno_nao_recusa(),
        _selftest_timeout_nomeado(),
        _selftest_guarda_recursao(),
    ]
    return (not falhou) and all(c is True or c is SELFTEST_SKIPPED for c in resultados)
