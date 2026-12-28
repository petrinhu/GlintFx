#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# blob_selftests.py - CI-SPLIT-PER-OS A5 etapa 3 (decisao do CTO, 29/09/2026):
# roda os `--selftest` Python sobre o ARQUIVO COMMITAVEL (o indice do git, extraido
# em outro diretorio) e nao sobre a working tree. Fecha a CLASSE do achado das
# fixtures do P1: o preci local roda sobre a working tree (onde existem arquivos
# ignorados, nao adicionados ou gerados), e o CI roda sobre o blob commitado.
#
# O UNIVERSO e' LIDO de tests/CMakeLists.txt do proprio blob, nunca de lista a mao: todo
# `add_test` com `LABELS selftest`. Roda `python <script> --selftest` e `<script>.sh
# --selftest`. Fora SO' o que traz, no bloco de comentarios logo acima do add_test,
# `# glintfx-blob: fora - <motivo>` (declaracao FAIL-CLOSED: sem motivo reprova; forma nao
# rodavel sem declaracao reprova; a saida NOMEIA cada um com o motivo). Nada de heuristica
# por substring no texto do script (B-2, CTO 29/09: excluia scripts leves por citarem cmake
# num comentario).
#
# Imprime SEMPRE "N registrados, R rodados, F fora (declarado), falharam K" (GL-40) e o tempo.
# Reprova se algum falhar, se 0 rodarem, ou se a conta rodados + fora == registrados nao
# fechar (registrados = contagem INDEPENDENTE por `LABELS selftest`, nao o resultado da
# propria varredura - B-3, a trava que nao pode falhar).
#
# Usage:
#   blob_selftests.py --root <raiz-extraida-do-indice>
#   blob_selftests.py --selftest

import contextlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

SCRIPT_NAME = "blob_selftests.py"
PER_SCRIPT_TIMEOUT_S = 180
_COMMAND_RE = re.compile(r'"\$\{GLINTFX_PYTHON3_EXECUTABLE\}"\s+"([^"]+)"[^)]*?--selftest', re.DOTALL)


def _block(text, start):
    depth = 0
    for i in range(start, len(text)):
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
            if depth == 0:
                return text[start:i + 1]
    return text[start:]


_SH_RE = re.compile(r'"\$\{(?:CMAKE_CURRENT_SOURCE_DIR|PROJECT_SOURCE_DIR)\}/([^"]+\.sh)"\s+--selftest')
_ISENTO_RE = re.compile(r"#\s*glintfx-armadilha:\s*isento\b[ \t]*(?:-[ \t]*(\S[^\n]*))?")
# C-b: texto que EXECUTA o laboratorio da VM ou ferramenta de VM/rede (fora de comentario)
_TOCA_VM_RE = re.compile(r"tools/win-vm-lab/|(?<![\w./-])(?:virsh|virt-install|qemu-[a-z0-9_-]+|ssh|scp)(?![\w-])")
_DECL_RE = re.compile(r"#\s*glintfx-blob:\s*fora\b[ \t]*(?:-[ \t]*(\S[^\n]*))?")


def _comment_block_above(cmake_text, offset):
    linhas = cmake_text[:offset].splitlines()
    acima = []
    i = len(linhas) - 1
    while i >= 0 and (linhas[i].lstrip().startswith("#") or not linhas[i].strip()):
        acima.append(linhas[i])
        i -= 1
    return "\n".join(acima)


def _resolve(caminho):
    return os.path.normpath(caminho.replace("${CMAKE_CURRENT_SOURCE_DIR}", "tests").replace("${PROJECT_SOURCE_DIR}", "."))


def toca_vm(texto):
    """LIMITE DECLARADO (C-2, CTO): so' ve o TEXTO do proprio script. Chamada INDIRETA (um helper.sh ou
    outro script que chama virsh) e heredoc/string que vira comando nao sao vistos: o gate estatico e'
    uma rede, nao uma prova; quem prende de verdade e' o isolamento do bwrap. True se alguma linha que nao e' comentario cita o laboratorio da VM ou virsh/virt-install/qemu-*/ssh/scp."""
    return any(_TOCA_VM_RE.search(linha) for linha in texto.split("\n") if not linha.lstrip().startswith("#"))


def _sem_comentarios(texto):
    """Apaga `#...` ate o fim da linha (cmake), preservando as demais linhas."""
    return "\n".join(re.sub(r"#.*", "", linha) for linha in texto.split("\n"))


def _primeiro_token_e_envoltorio(bloco):
    """C-1 (CTO): o PRIMEIRO token do COMMAND e' run_com_armadilha.sh. Comentario ou argumento com o
    nome do envoltorio nao envolve (o ctest rodaria o laboratorio no hospedeiro)."""
    m = re.search(r'COMMAND\s+"?([^"\s)]+)"?', _sem_comentarios(bloco))
    return bool(m) and m.group(1).endswith("/run_com_armadilha.sh")


def _has_selftest_label(bloco):
    """`LABELS selftest`, `LABELS "selftest"`, `LABELS "consume;selftest"` e a forma
    `PROPERTY LABELS selftest` do set_property (A-1: o parse antigo so' lia a primeira)."""
    for m in re.finditer(r'LABELS\s+(?:"([^"]*)"|([^\s)]+))', bloco):
        if "selftest" in (m.group(1) or m.group(2) or "").split(";"):
            return True
    return False


def _enclosing_condition(cmake_text, offset):
    """Condicao dos `if()` abertos no ponto `offset` ('' se o registro e' incondicional).
    Comentarios sao apagados antes (offsets preservados): `# if(UNIX)` num comentario nao conta."""
    limpo = re.sub(r"#[^\n]*", lambda m: " " * len(m.group(0)), cmake_text[:offset])
    pilha = []
    for m in re.finditer(r"\b(if|elseif|else|endif)\s*\(", limpo, re.IGNORECASE):
        # parenteses aninhados: `if(NOT (A AND B))` fecha no `)` que zera a profundidade
        fundo, i = 1, m.end()
        while i < len(limpo) and fundo:
            fundo += (limpo[i] == "(") - (limpo[i] == ")")
            i += 1
        palavra, cond = m.group(1).lower(), " ".join(limpo[m.end():i - 1].split())
        if palavra == "if":
            pilha.append(cond)
        elif palavra in ("elseif", "else") and pilha:
            pilha[-1] = f"{palavra}({cond})"
        elif palavra == "endif" and pilha:
            pilha.pop()
    return " E ".join(pilha)


def registered_selftests(cmake_text):
    """([entrada], nomes_por_label): toda `add_test` com `LABELS selftest`. Entrada =
    {nome, forma ('py' | 'sh' | None), script, fora (None | motivo | '' se declarada sem motivo)}.
    `nomes_por_label` e' a contagem INDEPENDENTE (set_tests_properties ... LABELS selftest)."""
    props = {}
    for m in re.finditer(r"set_tests_properties\s*\(", cmake_text):
        bloco = _block(cmake_text, m.start())
        nome = re.match(r"set_tests_properties\s*\(\s*(\S+)", bloco)
        if nome:
            props[nome.group(1)] = props.get(nome.group(1), "") + bloco
    for m in re.finditer(r"set_property\s*\(\s*TEST\s+", cmake_text):
        bloco = _block(cmake_text, m.start())
        alvo = re.match(r"set_property\s*\(\s*TEST\s+(.+?)\s+(?:APPEND\s+)?PROPERTY\s+", bloco, re.DOTALL)
        if alvo:
            for nome in alvo.group(1).split():
                props[nome] = props.get(nome, "") + bloco
    por_label = {n for n, b in props.items() if _has_selftest_label(b)}
    entradas = []
    for m in re.finditer(r"add_test\s*\(", cmake_text):
        bloco = _block(cmake_text, m.start())
        nome = re.search(r"NAME\s+(\S+)", bloco)
        if not nome or nome.group(1) not in por_label:
            continue
        decl = _DECL_RE.search(_comment_block_above(cmake_text, m.start()))
        fora = None if not decl else (decl.group(1) or "").strip()
        py = _COMMAND_RE.search(bloco)
        sh = _SH_RE.search(bloco)
        if py:
            forma, script = "py", _resolve(py.group(1))
        elif sh:
            forma, script = "sh", _resolve("${PROJECT_SOURCE_DIR}/" + sh.group(1)) if "PROJECT_SOURCE_DIR" in sh.group(0) else _resolve("${CMAKE_CURRENT_SOURCE_DIR}/" + sh.group(1))
        else:
            forma, script = None, None
        acima = _comment_block_above(cmake_text, m.start())
        isento = _ISENTO_RE.search(acima)
        entradas.append({"nome": nome.group(1), "forma": forma, "script": script, "fora": fora,
                         "envolvido": _primeiro_token_e_envoltorio(bloco),
                         "comando_toca_vm": toca_vm(_sem_comentarios(bloco)),
                         "isento": None if not isento else (isento.group(1) or "").strip(),
                         "cond": _enclosing_condition(cmake_text, m.start())})
    return entradas, por_label


def ctest_selftest_names(json_path):
    """Nomes que o ctest REAL lista para `-L '^selftest$' --show-only=json-v1` (fonte
    independente do parse de texto: entende toda forma valida de CMake)."""
    with open(json_path, "r", encoding="utf-8") as handle:
        dados = json.load(handle)
    return {t["name"] for t in dados.get("tests", [])}


def crosscheck(entradas, nomes_ctest):
    """Erros da comparacao IGUAL entre o parse e o ctest. (a) no ctest e fora do parse: o
    selftest SUMIU calado do universo do --blob (LABELS entre aspas, lista com `;`,
    set_property); (b) rodavel no parse e ausente no ctest. `fora` declarado pode faltar
    no ctest SO' se o add_test esta dentro de um if() (R-1: registro incondicional que some
    do ctest reprova); ausentes_condicionais() lista cada um com a condicao."""
    erros = []
    parseados = {e["nome"] for e in entradas}
    for nome in sorted(nomes_ctest - parseados):
        erros.append(f"{nome}: o ctest lista como selftest e o --blob nao enxerga (forma de LABELS que o parse nao le) - fora do universo, calado")
    for e in entradas:
        if e["fora"] is None and e["nome"] not in nomes_ctest:
            erros.append(f"{e['nome']}: o --blob roda e o ctest nao lista como selftest (registro condicional ou LABELS diferente)")
        if e["fora"] is not None and e["nome"] not in nomes_ctest and not e.get("cond", ""):
            erros.append(f"{e['nome']}: declarado fora e ausente do ctest, mas o add_test e' INCONDICIONAL (sem if()) - registro que sumiu, nao teste de outra plataforma")
    return erros


def ausentes_condicionais(entradas, nomes_ctest):
    """Linhas impressas (R-1) para cada `fora` ausente do ctest sob if(): o leitor ve a condicao."""
    return [f"fora ausente do ctest sob if({e['cond']}): {e['nome']}"
            for e in entradas if e["fora"] is not None and e["nome"] not in nomes_ctest and e.get("cond", "")]


# A real call is a whole line: either bare `stage_blob` or wrapped as `timed_stage "<label>" stage_blob`
# (the form tools/preci.sh uses since the timing wrapper). A comment, a string, a definition
# `stage_blob() {` or `timed_stage "..." other_stage` never matches.
_STAGE_BLOB_CALL_RE = re.compile(r'^[ \t]+(?:timed_stage[ \t]+"[^"\n]*"[ \t]+)?stage_blob[ \t]*$', re.MULTILINE)


def preci_blob_errors(preci_text):
    """`run_full_pipeline` (o que --fast e o modo vazio despacham) chama stage_blob: a
    decisao do CTO e' que o --blob entre no --fast por padrao. Achado real: a primeira
    insercao caiu em run_lint_only e ficou 'entregue' sem rodar nunca."""
    m = re.search(r"^run_full_pipeline\(\) \{\n(.*?)^\}\n", preci_text, re.MULTILINE | re.DOTALL)
    if not m:
        return ["run_full_pipeline nao encontrado em tools/preci.sh - varredura vazia (GL-40)"]
    if not _STAGE_BLOB_CALL_RE.search(m.group(1)):
        return ["run_full_pipeline (o --fast e o modo vazio) nao chama stage_blob - o estagio --blob nao roda no espelho local"]
    return []


def ensure_git(root):
    """O blob e' uma COPIA do indice sem .git, e muitos selftests chamam `git ls-files`
    (como no CI, que roda num checkout). Vira um repositorio git descartavel com tudo
    adicionado - so' os arquivos do blob, nenhum ignorado ou nao rastreado do original."""
    if os.path.isdir(os.path.join(root, ".git")):
        return
    for args in (["init", "-q"], ["add", "-A", "-f"]):
        subprocess.run(["git", "-C", root, *args], check=True, capture_output=True)


def _run_one(root, entrada):
    caminho = os.path.join(root, entrada["script"])
    cmd = [sys.executable, caminho, "--selftest"] if entrada["forma"] == "py" else ["bash", caminho, "--selftest"]
    t0 = time.monotonic()
    # D-A27 (GL-09/L-50 global, C-1/C-b): o selftest cujo add_test usa run_com_armadilha.sh roda DENTRO do
    # bwrap dele, vindo do BLOB; run_all EXIGE o envoltorio de todo selftest que toca a VM.
    if entrada.get("envolvido"):
        envoltorio = os.path.join(root, "tests", "tools", "armadilha", "run_com_armadilha.sh")
        if not os.path.isfile(envoltorio):
            return False, 0.0, "tests/tools/armadilha/run_com_armadilha.sh ausente no blob - o selftest do win-vm-lab nao roda sem o envoltorio (D-A27)"
        cmd = ["bash", envoltorio, *cmd]
    try:
        r = subprocess.run(
            cmd, cwd=root, capture_output=True, text=True, timeout=PER_SCRIPT_TIMEOUT_S,
            # TEST-CRASH-QUIET (13/10/2026): o interpretador destes selftests vai a quem precisa dele pelo
            # nome (o exec_fixture.sh --selftest roda o die_quietly.py com ele), como o ctest faz pelo
            # ENVIRONMENT; nunca presumido. PYTHONNOUSERSITE=1: nenhum le a pasta de pacotes do usuario.
            env={**os.environ, "PYTHONDONTWRITEBYTECODE": "1", "GLINTFX_PYTHON3": sys.executable,
                 "PYTHONNOUSERSITE": "1"},
        )
        ok, saida = r.returncode == 0, (r.stdout + r.stderr)
    except subprocess.TimeoutExpired:
        ok, saida = False, f"timeout de {PER_SCRIPT_TIMEOUT_S} s"
    return ok, time.monotonic() - t0, saida.strip()


_NOME_DE_LOG_RE = re.compile(r"[A-Za-z0-9_.-]+")


def _grava_saida(saida_dir, nome, saida):
    """Grava a saida INTEIRA de um selftest que falhou em <saida_dir>/<nome>.log e devolve o caminho.
    Nome fora de [A-Za-z0-9_.-] ou com '..' nao grava nada (levanta ValueError): nunca sai da pasta."""
    if not _NOME_DE_LOG_RE.fullmatch(nome) or ".." in nome:
        raise ValueError(f"nome de log invalido {nome!r} (so' [A-Za-z0-9_.-], sem '..')")
    os.makedirs(saida_dir, exist_ok=True)
    caminho = os.path.join(saida_dir, f"{nome}.log")
    with open(caminho, "w", encoding="utf-8") as handle:
        handle.write(saida + "\n")
    return caminho


def _linha_falha(nome, script, seg, saida, saida_dir):
    """A linha FALHOU leva so' o fim da saida (bordo de 300 caracteres). Com saida_dir, a saida
    inteira vai ao log e a linha cita o caminho dele, para a assercao que reprovou nao se perder."""
    cauda = saida[-300:]
    if saida_dir is None:
        return f"FALHOU {nome} ({script}, {seg:.1f} s): {cauda}"
    try:
        caminho = _grava_saida(saida_dir, nome, saida)
    except ValueError as erro:
        return f"FALHOU {nome} ({script}, {seg:.1f} s): {cauda} ({erro}; saida nao gravada)"
    except OSError as erro:
        # a falha de gravacao reprova o selftest pela linha FALHOU; nao derruba o laco (os seguintes rodam)
        return f"FALHOU {nome} ({script}, {seg:.1f} s): {cauda} (falha ao gravar o log em {saida_dir}: {erro})"
    return f"FALHOU {nome} ({script}, {seg:.1f} s): {cauda} (saida completa: {caminho})"


def run_all(root, ctest_json=None, saida_dir=None):
    """(rc, linhas). Todo selftest registrado RODA, a menos que o add_test traga logo acima
    `# glintfx-blob: fora - <motivo>` (declaracao fail-closed: sem motivo reprova; forma nao
    rodavel sem declaracao reprova). Conta: rodados + fora == registrados (registrados =
    contagem independente por LABELS selftest); 0 rodados reprova."""
    cmake_path = os.path.join(root, "tests", "CMakeLists.txt")
    if not os.path.isfile(cmake_path):
        return 1, [f"{cmake_path} ausente - varredura vazia (GL-40)"]
    with open(cmake_path, "r", encoding="utf-8") as handle:
        entradas, por_label = registered_selftests(handle.read())
    if not entradas:
        return 1, ["varredura vazia: nenhum selftest registrado com LABELS selftest (GL-40)"]
    ensure_git(root)
    linhas, falharam, erros = [], [], []
    if ctest_json is not None:
        nomes_ctest = ctest_selftest_names(ctest_json)
        erros.extend(crosscheck(entradas, nomes_ctest))
        linhas.extend(ausentes_condicionais(entradas, nomes_ctest))
    rodados = fora = 0
    isentos = sum(1 for e in entradas if e.get("isento"))
    inicio = time.monotonic()
    nomes_add = {e["nome"] for e in entradas}
    for fantasma in sorted(por_label - nomes_add):
        erros.append(f"{fantasma}: LABELS selftest sem add_test correspondente (contagem independente diverge)")
    for e in entradas:
        nome = e["nome"]
        if e["fora"] is not None:
            if not e["fora"]:
                erros.append(f"{nome}: `# glintfx-blob: fora` sem motivo (use `- <motivo>`) - declaracao fail-closed")
                continue
            fora += 1
            linhas.append(f"fora: {nome} - {e['fora']}")
            continue
        if e["forma"] is None:
            erros.append(f"{nome}: forma nao rodavel (nem `python --selftest` nem `.sh --selftest`) e sem declaracao `# glintfx-blob: fora - <motivo>`")
            continue
        if e.get("isento") is not None and e.get("comando_toca_vm"):
            erros.append(f"{nome}: `# glintfx-armadilha: isento` e' INVALIDO - o COMMAND executa o laboratorio da VM ou virsh/qemu-*/ssh/scp; use run_com_armadilha.sh (I-1)")
            continue
        if e.get("isento") is not None and not e["isento"]:
            erros.append(f"{nome}: `# glintfx-armadilha: isento` sem motivo (use `- <motivo>`) - declaracao fail-closed")
            continue
        caminho_script = os.path.join(root, e["script"])
        if os.path.isfile(caminho_script) and not e.get("envolvido") and e.get("isento") is None:
            with open(caminho_script, "r", encoding="utf-8", errors="replace") as h:
                if toca_vm(h.read()):
                    erros.append(f"{nome}: o texto de {e['script']} executa o laboratorio da VM ou virsh/qemu-*/ssh/scp e o add_test NAO usa run_com_armadilha.sh (nem declara `# glintfx-armadilha: isento - <motivo>`)")
                    continue
        if not os.path.isfile(os.path.join(root, e["script"])):
            falharam.append(nome)
            rodados += 1
            linhas.append(f"FALHOU {nome}: {e['script']} ausente no blob")
            continue
        rodados += 1
        ok, seg, saida = _run_one(root, e)
        if not ok:
            falharam.append(nome)
            linhas.append(_linha_falha(nome, e["script"], seg, saida, saida_dir))
    total_s = time.monotonic() - inicio
    registrados = len(por_label)
    if rodados == 0:
        erros.append("0 rodado(s): nenhum selftest rodou (tudo declarado fora ou coleta quebrada) - nao e' verde (GL-40)")
    if rodados + fora + len(erros) != registrados and not erros:
        erros.append(f"conta quebrada: {rodados} rodado(s) + {fora} fora != {registrados} registrado(s)")
    linhas.extend(f"ERRO {e}" for e in erros)
    linhas.append(
        f"blob: {registrados} registrado(s), {rodados} rodado(s), {fora} fora (declarado), {isentos} isento(s) (declarado), falharam {len(falharam)}, "
        f"{len(erros)} erro(s) de declaracao, {total_s:.0f} s"
    )
    return (1 if (falharam or erros) else 0), linhas


# --- selftest -----------------------------------------------------------


def _fake_root(scripts, cmake_extra="", base=None):
    """scripts: {arquivo: (conteudo|None, registrado, comentario_acima|None, forma)}; forma
    'py' (`python x.py --selftest`), 'sh' (`x.sh --selftest`) ou 'pwsh'."""
    raiz = tempfile.mkdtemp(prefix="glintfx-blob-", dir=base)
    os.makedirs(os.path.join(raiz, "tests", "tools"))
    aqui = os.path.dirname(os.path.abspath(__file__))
    shutil.copytree(os.path.join(aqui, "armadilha"), os.path.join(raiz, "tests", "tools", "armadilha"))
    # o envoltorio da raiz falsa e' o DUBLE sem bwrap: a logica do --blob e' provada igual em todo sistema
    shutil.copy(os.path.join(aqui, "fixtures", "armadilha_sem_bwrap", "run_com_armadilha.sh"),
                os.path.join(raiz, "tests", "tools", "armadilha", "run_com_armadilha.sh"))
    cmake = []
    for nome, (conteudo, registrado, comentario, forma) in scripts.items():
        if conteudo is not None:
            caminho = os.path.join(raiz, "tests", "tools", nome)
            os.makedirs(os.path.dirname(caminho), exist_ok=True)
            with open(caminho, "w", encoding="utf-8") as h:
                h.write(conteudo)
            os.chmod(caminho, 0o755)
        if registrado:
            stem = nome.rsplit(".", 1)[0]
            if forma == "py":
                cmd = f'"${{GLINTFX_PYTHON3_EXECUTABLE}}"\n        "${{CMAKE_CURRENT_SOURCE_DIR}}/tools/{nome}" --selftest'
            elif forma == "sh":
                cmd = f'"${{CMAKE_CURRENT_SOURCE_DIR}}/tools/{nome}" --selftest'
            elif forma == "shcom":
                cmd = f'"${{CMAKE_CURRENT_SOURCE_DIR}}/tools/{nome}" --selftest\n        # run_com_armadilha.sh (so\' comentario)'
            elif forma == "sharg":
                cmd = f'"${{CMAKE_CURRENT_SOURCE_DIR}}/tools/{nome}" --selftest "${{PROJECT_SOURCE_DIR}}/tests/tools/armadilha/run_com_armadilha.sh"'
            elif forma == "shw":
                cmd = f'"${{PROJECT_SOURCE_DIR}}/tests/tools/armadilha/run_com_armadilha.sh" "${{CMAKE_CURRENT_SOURCE_DIR}}/tools/{nome}" --selftest'
            else:
                cmd = f'"${{GLINTFX_PWSH_EXECUTABLE}}" -NoProfile -File "${{PROJECT_SOURCE_DIR}}/tools/{nome}" -SelfTest'
            acima = (comentario + "\n") if comentario else ""
            cmake.append(
                f"{acima}add_test(\n    NAME {stem}_selftest\n    COMMAND {cmd}\n)\n"
                f"set_tests_properties({stem}_selftest PROPERTIES LABELS selftest)\n"
            )
    with open(os.path.join(raiz, "tests", "CMakeLists.txt"), "w", encoding="utf-8") as h:
        h.write("".join(cmake) + cmake_extra)
    return raiz


@contextlib.contextmanager
def _raiz_falsa(scripts, cmake_extra="", base=None):
    """Dona unica do CICLO DE VIDA da raiz falsa (F0): criada por _fake_root e REMOVIDA no finally,
    SEM ignore_errors (falha de remocao reprova, nao some)."""
    raiz = _fake_root(scripts, cmake_extra, base)
    try:
        yield raiz
    finally:
        shutil.rmtree(raiz)


def _check(nome, condicao, detalhe=""):
    print(f"selftest: {nome} {'OK' if condicao else 'FALHOU'}" + ("" if condicao else f" - {detalhe}"))
    return condicao


def selftest_main():
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    ok_py = "import sys\nsys.exit(0)\n"
    ruim_py = "import sys\nsys.exit(1)\n"
    ok_sh = "#!/bin/sh\nexit 0\n"
    ruim_sh = "#!/bin/sh\nexit 1\n"
    cita_cmake = "# este comentario cita cmake, docker e pwsh\nimport sys\nsys.exit(0)\n"
    controles = []

    def roda(scripts, extra="", base=None):
        with _raiz_falsa(scripts, extra, base) as raiz:
            return run_all(raiz)

    # F0 (CTO): a raiz falsa que o roda() cria SOME ao fim (antes vazava ~18 diretorios por --selftest).
    # Conta dentro de um diretorio PRIVADO do controle, nunca no $TMPDIR compartilhado (o stage_blob do
    # preci e outra instancia do selftest criam glintfx-blob-* ao mesmo tempo e o delta mentiria).
    privado = tempfile.mkdtemp(prefix="glintfx-blobpriv-")
    try:
        antes = len([n for n in os.listdir(privado) if n.startswith("glintfx-blob-")])
        roda({"a.py": (ok_py, True, None, "py")}, base=privado)
        depois = len([n for n in os.listdir(privado) if n.startswith("glintfx-blob-")])
        controles.append(_check("F0: roda() nao deixa glintfx-blob-* para tras (delta 0 no diretorio privado)", antes == 0 and depois == 0, f"antes={antes} depois={depois}"))
    finally:
        shutil.rmtree(privado)
    rc, linhas = roda({"a.py": (ok_py, True, None, "py"), "b.py": (ok_py, True, None, "py")})
    controles.append(_check("POSITIVO (2 registrados, 2 rodados, 0 falharam)", rc == 0 and "2 rodado(s)" in linhas[-1] and "falharam 0" in linhas[-1], str(linhas)))
    rc, linhas = roda({"a.py": (ok_py, True, None, "py"), "b.py": (ruim_py, True, None, "py")})
    controles.append(_check("um selftest falha: reprova, nomeando-o", rc == 1 and any("FALHOU b_selftest" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "b.sh": (ruim_sh, True, None, "sh")})
    controles.append(_check("B-1: o `.sh --selftest` tambem RODA (e reprova quando falha)", rc == 1 and any("FALHOU b_selftest" in l for l in linhas) and "2 rodado(s)" in linhas[-1], str(linhas)))
    rc, linhas = roda({"a.py": (ok_py, True, None, "py"), "x.ps1": (None, True, "# glintfx-blob: fora - precisa de pwsh", "pwsh")})
    controles.append(_check("B-1: o que nao roda fica fora SO' por declaracao, e a saida NOMEIA o motivo",
                            rc == 0 and any("fora: x_selftest - precisa de pwsh" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"a.py": (ok_py, True, None, "py"), "x.ps1": (None, True, None, "pwsh")})
    controles.append(_check("B-1: forma nao rodavel SEM declaracao reprova (fail-closed)", rc == 1 and any("x_selftest" in l and "declaracao" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"a.py": (ok_py, True, None, "py"), "p.py": (ok_py, True, "# glintfx-blob: fora", "py")})
    controles.append(_check("B-2: declaracao SEM motivo reprova", rc == 1 and any("p_selftest" in l and "motivo" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"a.py": (cita_cmake, True, None, "py")})
    controles.append(_check("B-2: script que so' CITA cmake em comentario continua RODANDO (mutante da heuristica por substring)",
                            rc == 0 and "1 rodado(s)" in linhas[-1] and "0 fora" in linhas[-1], str(linhas)))
    rc, linhas = roda({"a.py": (ok_py, True, "# glintfx-blob: fora - pesado (cmake)", "py")})
    controles.append(_check("B-3: 0 rodados REPROVA (tudo declarado fora nao e' verde)", rc == 1 and any("0 rodado" in l or "nenhum" in l for l in linhas), str(linhas)))
    toca = "#!/usr/bin/env bash\nvirsh -c test:///default domstate duble-dom >/dev/null 2>&1\nexit 0\n"
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "t.sh": (toca, True, None, "shw")})
    controles.append(_check("D-A27: selftest COM envoltorio que sai 0 mas toca virsh REPROVA, nomeando ARMADILHA e virsh",
                            rc == 1 and any("FALHOU" in l and "t_selftest" in l and "ARMADILHA" in l and "virsh" in l for l in linhas), str(linhas)))
    # C-b: gate estatico - o selftest que toca a VM SEM envoltorio reprova (mutante: fixture fora do win-vm-lab)
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "fora.sh": (toca, True, None, "sh")})
    controles.append(_check("C-b: selftest FORA do win-vm-lab que chama virsh SEM run_com_armadilha.sh REPROVA, nomeando",
                            rc == 1 and any("fora_selftest" in l and "run_com_armadilha.sh" in l for l in linhas), str(linhas)))
    lab = "#!/usr/bin/env bash\nbash tools/win-vm-lab/rodar-um.sh x\nexit 0\n"
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "lab.sh": (lab, True, None, "sh")})
    controles.append(_check("C-b: selftest que EXECUTA tools/win-vm-lab/ sem envoltorio REPROVA",
                            rc == 1 and any("lab_selftest" in l and "run_com_armadilha.sh" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "cita.sh": ("#!/usr/bin/env bash\n# so cita virsh e ssh num comentario\nexit 0\n", True, None, "sh")})
    controles.append(_check("C-b: script que so' cita virsh em COMENTARIO nao precisa de envoltorio", rc == 0, str(linhas)))
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "iso.sh": (toca, True, "# glintfx-armadilha: isento - so' cita a ferramenta em fixture inofensiva", "sh")})
    controles.append(_check("C-b: `# glintfx-armadilha: isento - <motivo>` isenta", rc == 0, str(linhas)))
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "iso.sh": (toca, True, "# glintfx-armadilha: isento", "sh")})
    controles.append(_check("C-b: isento SEM motivo reprova", rc == 1 and any("iso_selftest" in l and "motivo" in l for l in linhas), str(linhas)))
    # I-1 (CTO): isento NAO vale quando o COMMAND executa o laboratorio ou ferramenta de VM/rede
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"),
                       "win-vm-lab/x.sh": (ok_sh, True, "# glintfx-armadilha: isento - qualquer motivo", "sh")})
    controles.append(_check("I-1: `isento` acima de add_test que executa tools/win-vm-lab/ e' INVALIDO e reprova, nomeando",
                            rc == 1 and any(l.startswith("ERRO ") and "x_selftest" in l and "isento" in l and "INVALIDO" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "iso.sh": (toca, True, "# glintfx-armadilha: isento - so' cita fixture", "sh")})
    controles.append(_check("I-1(b): a linha do blob CONTA os isentos", rc == 0 and "1 isento(s)" in linhas[-1], str(linhas)))
    # C-1 (CTO): "envolvido" = o PRIMEIRO token do COMMAND e' o envoltorio
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "c.sh": (toca, True, None, "shcom")})
    controles.append(_check("C-1: `run_com_armadilha.sh` so' em COMENTARIO do add_test nao envolve: reprova, nomeando",
                            rc == 1 and any(l.startswith("ERRO c_selftest") and "run_com_armadilha.sh" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"a.sh": (ok_sh, True, None, "sh"), "g.sh": (toca, True, None, "sharg")})
    controles.append(_check("C-1: `run_com_armadilha.sh` como ARGUMENTO (nao primeiro token) nao envolve: reprova, nomeando",
                            rc == 1 and any(l.startswith("ERRO g_selftest") and "run_com_armadilha.sh" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"sumiu.py": (None, True, None, "py"), "a.py": (ok_py, True, None, "py")})
    controles.append(_check("registrado mas AUSENTE no blob reprova (o defeito das fixtures)", rc == 1 and any("ausente no blob" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"a.py": (ok_py, False, None, "py")})
    controles.append(_check("VARREDURA VAZIA (nenhum selftest registrado) reprova", rc == 1 and "varredura vazia" in linhas[0], str(linhas)))
    # B-3: a conta rodados + fora == registrados usa uma contagem INDEPENDENTE (LABELS selftest)
    rc, linhas = roda({"a.py": (ok_py, True, None, "py")}, extra="set_tests_properties(fantasma_selftest PROPERTIES LABELS selftest)\n")
    controles.append(_check("B-3: LABELS selftest de um teste que nao tem add_test reprova (contagem independente)", rc == 1 and any("fantasma_selftest" in l for l in linhas), str(linhas)))
    rc, linhas = roda({"a.py": (ok_py, True, "# glintfx-blob: fora - motivo qualquer", "py"), "b.py": (ok_py, True, None, "py")})
    controles.append(_check("a linha de escopo soma: rodados + fora == registrados", "1 rodado(s), 1 fora" in linhas[-1] and "2 registrado(s)" in linhas[-1], str(linhas)))
    # A-1 (CTO 29/09): fonte INDEPENDENTE - `ctest -L '^selftest$' --show-only=json-v1`. As tres
    # formas validas do CMake (LABELS entre aspas, lista com `;`, set_property) sumiam calado do
    # parse; o ctest REAL (fixture gerado por ctest 4.3.0) as lista.
    raiz_fx = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures", "blob_probe")
    with open(os.path.join(raiz_fx, "CMakeLists.txt"), "r", encoding="utf-8") as h:
        entradas_probe, _labels = registered_selftests(h.read())
    nomes_ctest = ctest_selftest_names(os.path.join(raiz_fx, "ctest-selftest-show.json"))
    erros_x = crosscheck(entradas_probe, nomes_ctest)
    controles.append(_check("A-1: o ctest REAL lista 4 selftests (simples, aspas, lista, set_property)", len(nomes_ctest) == 4, str(nomes_ctest)))
    controles.append(_check("A-1: o parse le as 4 formas validas de LABELS e o cruzamento com o ctest fecha IGUAL",
                            {e["nome"] for e in entradas_probe} == nomes_ctest and not crosscheck(entradas_probe, nomes_ctest), str(entradas_probe)))
    so_simples = [e for e in entradas_probe if e["nome"] == "simples_selftest"]
    erros_x = crosscheck(so_simples, nomes_ctest)
    controles.append(_check("A-1: parse cego as 3 formas (o defeito do CTO) e' NOMEADO no cruzamento (aspas, lista, set_property)",
                            all(any(n in e for e in erros_x) for n in ("aspas_selftest", "lista_selftest", "propriedade_selftest")), str(erros_x)))
    controles.append(_check("A-1: a forma simples nao e' acusada", not any("simples_selftest" in e for e in erros_x), str(erros_x)))
    controles.append(_check("A-1: diferenca no OUTRO sentido (rodavel no blob que o ctest nao lista) reprova, nomeando",
                            any("fantasma_selftest" in e for e in crosscheck([{"nome": "fantasma_selftest", "forma": "py", "script": "x", "fora": None}], set()))))
    win = {"nome": "win_selftest", "forma": None, "script": None, "fora": "pwsh", "cond": "WIN32"}
    controles.append(_check("R-1: declarado fora e ausente do ctest SOB if() NAO e' acusado, e e' impresso com a condicao",
                            not crosscheck([win], set()) and ausentes_condicionais([win], set()) == ["fora ausente do ctest sob if(WIN32): win_selftest"]))
    controles.append(_check("R-1: declarado fora e ausente do ctest com add_test INCONDICIONAL REPROVA, nomeando",
                            any("fantasma_selftest" in e and "INCONDICIONAL" in e
                                for e in crosscheck([{"nome": "fantasma_selftest", "forma": None, "script": None, "fora": "x", "cond": ""}], set()))))
    cm = "# if(FALSO) so' num comentario\nif(UNIX)\n    if(NOT (WIN32 AND FOO))\n        add_test(NAME a_selftest COMMAND \"x\")\n    endif()\n    add_test(NAME b_selftest COMMAND \"x\")\nendif()\nadd_test(NAME c_selftest COMMAND \"x\")\n"
    ofs = lambda n: cm.index(f"NAME {n}_selftest")
    controles.append(_check("R-1: a condicao envolvente sai certa (aninhada, fechada, comentario ignorado)",
                            (_enclosing_condition(cm, ofs("a")), _enclosing_condition(cm, ofs("b")), _enclosing_condition(cm, ofs("c")))
                            == ("UNIX E NOT (WIN32 AND FOO)", "UNIX", ""), str((_enclosing_condition(cm, ofs("a")), _enclosing_condition(cm, ofs("b")), _enclosing_condition(cm, ofs("c"))))))
    with _raiz_falsa({"a.py": (ok_py, True, None, "py")}) as raiz_x:
        rc_x, linhas_x = run_all(raiz_x, ctest_json=os.path.join(raiz_fx, "ctest-selftest-show.json"))
    controles.append(_check("A-1: run_all com o json do ctest reprova quando o universo do blob difere do ctest (nomeando)",
                            rc_x == 1 and any("simples_selftest" in l or "propriedade_selftest" in l for l in linhas_x), str(linhas_x)))
    ok_preci = "run_full_pipeline() {\n    stage_format\n    stage_blob\n    stage_configure\n}\n\nrun_lint_only() {\n    stage_format\n}\n"
    controles.append(_check("preci: run_full_pipeline chama stage_blob passa", not preci_blob_errors(ok_preci), str(preci_blob_errors(ok_preci))))
    so_lint = "run_full_pipeline() {\n    stage_format\n    stage_configure\n}\n\nrun_lint_only() {\n    stage_format\n    stage_blob\n}\n"
    controles.append(_check("preci: stage_blob so' no run_lint_only (o erro real) reprova",
                            any("run_full_pipeline" in e for e in preci_blob_errors(so_lint)), str(preci_blob_errors(so_lint))))
    embrulhado = 'run_full_pipeline() {\n    timed_stage "1: clang-format" stage_format\n    timed_stage "2b: selftests (--blob), cruzados" stage_blob\n}\n'
    controles.append(_check("preci: stage_blob embrulhado em timed_stage passa", not preci_blob_errors(embrulhado), str(preci_blob_errors(embrulhado))))
    outro = 'run_full_pipeline() {\n    timed_stage "2b: stage_blob" stage_format\n    # timed_stage "x" stage_blob\n    echo "timed_stage y stage_blob"\n}\nstage_blob() {\n    :\n}\n'
    controles.append(_check("preci: timed_stage com OUTRO estagio, comentario, string e definicao reprovam", bool(preci_blob_errors(outro)), str(preci_blob_errors(outro))))
    fora = 'run_full_pipeline() {\n    stage_format\n}\nrun_lint_only() {\n    timed_stage "x" stage_blob\n}\n'
    controles.append(_check("preci: stage_blob embrulhado fora de run_full_pipeline reprova", bool(preci_blob_errors(fora)), str(preci_blob_errors(fora))))
    controles.append(_check("preci: sem run_full_pipeline reprova (varredura vazia)", bool(preci_blob_errors("nada\n"))))
    # SAIDA-INTEIRA (w9c-blob-saida): a saida de um selftest que falha nao pode ser cortada antes da assercao.
    falha_py = (
        "import sys\n"
        "print('SENTINELA-INICIO-42')\n"
        f"print('{'x' * 5000}')\n"
        "print('selftest: caso_x FALHOU - detalhe-42')\n"
        "sys.exit(1)\n"
    )
    saida_dir = tempfile.mkdtemp(prefix="glintfx-blob-saida-")
    try:
        with _raiz_falsa({"f.py": (falha_py, True, None, "py")}) as raiz_s:
            rc_s, linhas_s = run_all(raiz_s, saida_dir=saida_dir)
        log_s = os.path.join(saida_dir, "f_selftest.log")
        conteudo_s = open(log_s, "r", encoding="utf-8").read() if os.path.isfile(log_s) else ""
        controles.append(_check("SAIDA-INTEIRA: run_all grava <nome>.log com a sentinela e o detalhe-42, e a linha FALHOU cita o caminho",
                                rc_s == 1 and "SENTINELA-INICIO-42" in conteudo_s and "detalhe-42" in conteudo_s
                                and any("FALHOU f_selftest" in l and log_s in l for l in linhas_s),
                                f"log={os.path.isfile(log_s)} linhas={len(linhas_s)}"))
        saida_ok = tempfile.mkdtemp(prefix="glintfx-blob-saida-ok-")
        try:
            with _raiz_falsa({"a.py": (ok_py, True, None, "py")}) as raiz_ok:
                run_all(raiz_ok, saida_dir=saida_ok)
            controles.append(_check("SAIDA-INTEIRA: selftest que passa nao grava nada (delta 0 na pasta de saida)",
                                    not os.listdir(saida_ok), str(os.listdir(saida_ok))))
        finally:
            shutil.rmtree(saida_ok)
    finally:
        shutil.rmtree(saida_dir)
    # ERRO-GRAVACAO (w9c-blob-saida-2212): uma pasta de saida inutilizavel NAO derruba o laco: a linha
    # FALHOU diz a falha, e os selftests seguintes continuam rodando.
    bloqueio = tempfile.mkdtemp(prefix="glintfx-blob-bloq-")
    try:
        arquivo_bloq = os.path.join(bloqueio, "arquivo")
        with open(arquivo_bloq, "w", encoding="utf-8") as handle:
            handle.write("nao e' pasta\n")
        dir_ruim = os.path.join(arquivo_bloq, "saida")
        try:
            with _raiz_falsa({"f.py": (falha_py, True, None, "py"), "g.py": (falha_py, True, None, "py")}) as raiz_e:
                rc_e, linhas_e = run_all(raiz_e, saida_dir=dir_ruim)
            excecao_e = ""
        except Exception as exc:  # reprova o controle, sem derrubar o restante da suite
            rc_e, linhas_e, excecao_e = None, [], repr(exc)
        controles.append(_check("ERRO-GRAVACAO: pasta de saida inutilizavel gera FALHOU com 'falha ao gravar o log em', rc 1, e o laco segue (g_selftest tambem reprova)",
                                rc_e == 1 and any("FALHOU f_selftest" in l and "falha ao gravar o log em" in l for l in linhas_e)
                                and any("FALHOU g_selftest" in l for l in linhas_e),
                                f"rc={rc_e} excecao={excecao_e} linhas={linhas_e}"))
    finally:
        shutil.rmtree(bloqueio)
    # NOME-DE-LOG (w9c-blob-saida-2212): nome com barra ou '..' nao grava fora da pasta de saida.
    pasta_nomes = tempfile.mkdtemp(prefix="glintfx-blob-nomes-")
    try:
        saida_nomes = os.path.join(pasta_nomes, "saida")
        os.makedirs(saida_nomes)
        linhas_nome = [_linha_falha(n, "x.py", 0.0, "fim", saida_nomes) for n in ("../fuga", "sub/fuga", "ok-1_a.b")]
        escapou = any(os.path.exists(p) for p in (
            os.path.join(pasta_nomes, "fuga.log"), os.path.join(saida_nomes, "sub", "fuga.log"),
            os.path.join(pasta_nomes, "sub", "fuga.log")))
        controles.append(_check("NOME-DE-LOG: nome com '..' ou barra nao grava fora da pasta, a linha FALHOU diz 'nome de log invalido', e nome valido grava",
                                not escapou and "nome de log invalido" in linhas_nome[0] and "nome de log invalido" in linhas_nome[1]
                                and "saida completa" in linhas_nome[2] and os.path.isfile(os.path.join(saida_nomes, "ok-1_a.b.log")),
                                str(linhas_nome)))
    finally:
        shutil.rmtree(pasta_nomes)
    if not all(controles):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controles)} controles OK")


def main():
    args = sys.argv[1:]
    saida_dir = None
    if len(args) >= 2 and args[-2] == "--saida-dir":
        saida_dir, args = args[-1], args[:-2]
    if args and args[0] == "--selftest":
        selftest_main()
        return
    if len(args) == 2 and args[0] == "--check-preci":
        with open(args[1], "r", encoding="utf-8") as handle:
            erros = preci_blob_errors(handle.read())
        for e in erros:
            print(f"{SCRIPT_NAME}: {e}", file=sys.stderr)
        print(f"{SCRIPT_NAME}: run_full_pipeline chama stage_blob: {'nao' if erros else 'sim'}")
        sys.exit(1 if erros else 0)
    if len(args) in (2, 4) and args[0] == "--root":
        ctest_json = args[3] if len(args) == 4 and args[2] == "--ctest-json" else None
        rc, linhas = run_all(args[1], ctest_json, saida_dir)
        print("\n".join(linhas))
        sys.exit(rc)
    print("usage: blob_selftests.py --root <raiz> [--ctest-json <json>] [--saida-dir <dir>]  |  --check-preci <preci.sh>  |  --selftest", file=sys.stderr)
    sys.exit(2)


# Set to True by the selftest entry (selftest_main()) right after the entry-guard
# control below passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("blob_selftests.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


EXPECTED_MAIN_BLOCK = 'try:\n    main()\nexcept SystemExit as exit_request:\n    if exit_request.code in (None, 0):\n        _check_selftest_ran(sys.argv)\n    raise\n_check_selftest_ran(sys.argv)\n'


def _main_block_wiring_failure():
    """Reads this file's own source with ast and compares the __main__ block,
    statement by statement, with the expected wiring: the guard is a direct
    statement after the main call and another one inside the SystemExit handler.
    Returns None when the wiring matches, otherwise a short description."""
    import ast

    with open(__file__, encoding="utf-8") as handle:
        source = handle.read()
    main_test = ast.dump(ast.parse('__name__ == "__main__"', mode="eval").body)
    blocks = [node for node in ast.parse(source).body
              if isinstance(node, ast.If) and ast.dump(node.test) == main_test]
    if len(blocks) != 1:
        return f"bloco __main__ encontrado {len(blocks)} vez(es), eram 1"
    expected = ast.parse(EXPECTED_MAIN_BLOCK).body
    if [ast.dump(node) for node in blocks[0].body] != [ast.dump(node) for node in expected]:
        return "bloco __main__ difere da fiação esperada (guarda ausente ou em condição)"
    return None


def _selftest_entry_guard_control():
    """In-process control of the guard above: the sentinel is set to False,
    then True, and restored in finally. Exits 1 naming the case on failure."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["blob_selftests.py", "--selftest"], False, 1,
         "blob_selftests.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["blob_selftests.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["blob_selftests.py"], False, None, ""),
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
        failure = _main_block_wiring_failure()
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
