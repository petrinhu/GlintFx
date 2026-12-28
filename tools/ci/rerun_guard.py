#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# rerun_guard.py - CI-SPLIT-PER-OS A4 (docs/plano-ci-split-per-os.md secao
# 4.5 e D-A4): "no maximo uma reexecucao" e "so' falha de infraestrutura"
# sao CONTAVEIS, entao sao trava no proprio job, nao pratica (memoria
# feedback_aviso_no_briefing_nao_e_portao).
#
# Regra, decidida por github.run_attempt:
#   1        : nao faz nada.
#   >= 3     : reprova ("no maximo uma reexecucao").
#   2        : consulta a API do proprio GitHub (GITHUB_TOKEN, permissao
#              `actions: read`) o job de MESMO NOME na tentativa 1 e so'
#              deixa seguir se o passo que falhou la' era de PREPARO (do
#              inicio do job ate o marco "Preparo concluido", inclusive:
#              inicializacao de container, checkout, toolchain, piso). Se
#              falhou depois do marco (teste), reprova - "a segunda falha e'
#              tratada como real, e falha de teste nao se reexecuta". Job
#              que passou na tentativa 1 segue (reexecucao de tudo).
#   Resposta vazia/404/ilegivel da API, job nao encontrado, job sem o marco
#   ou falha sem passo identificavel: REPROVA, nunca "nao achei, entao pode".
#
# Job com `needs:` alem de `mudancas` (RERUN_DERIVADO=1, o portao exige a env se
# e so' se o job tem `needs:` fora de `mudancas`; I1 do D5, 26/11/2026): so' roda
# porque as pernas de que depende passaram. Se elas
# falharam em preparo, ele falha em "teste" na tentativa 1 sem culpa propria
# (ex.: parity). Na tentativa 2 ele segue se pelo menos um OUTRO job falhou e
# TODOS os outros falharam em preparo; qualquer outra falha de teste reprova.
# Os outros jobs derivados nao contam, nem a favor nem contra: ficam vermelhos
# pela mesma queda (run 52295123212: parity e final, um recusando o outro).
#
# O nome do job da tentativa atual vem de GET /actions/jobs/<check_run_id>
# (RERUN_CHECK_RUN_ID = ${{ job.check_run_id }}), e a tentativa 1 de GET
# /actions/runs/<run_id>/attempts/1/jobs (paginado).
#
# Autoteste: respostas REAIS da API gravadas em tests/tools/fixtures/
# rerun_guard/ (run 36523231561, tentativa 1, `gh api`), nunca escritas a
# mao; as variantes que a API real nao ofereceu (falha de preparo, lista
# vazia, marco ausente) sao MUTACOES desses arquivos reais, marcadas como
# tal.
#
# Usage:
#   rerun_guard.py             (no CI; le o ambiente)
#   rerun_guard.py --selftest

import datetime
import json
import os
import re
import sys
import urllib.error
import urllib.request

SCRIPT_NAME = "rerun_guard.py"
PREP_MARKER = "Preparo concluido"
FIXTURES = os.path.join(
    os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
    "tests", "tools", "fixtures", "rerun_guard",
)
# The `name:` of the ci.yml jobs with RERUN_DERIVADO: "1". The selftest compares this list with the ci.yml.
DERIVADOS = (
    "Paridade Linux x Windows (PARITY-GATE, GODS_LAWS.md GL-04)",
    "Windows - Lint (clang-tidy sobre src/)",
    "Final (confere o modo da rodada)",
)


# --- decisao pura (sem rede) -------------------------------------------


def e_derivado(nome, derivados=DERIVADOS):
    """A `${{ ... }}` in the name (matrix) matches any text."""
    return any(re.fullmatch(".*".join(re.escape(t) for t in re.split(r"\$\{\{.*?\}\}", d)), nome) for d in derivados)


def job_name_from_response(job_json):
    """Nome do job da resposta de GET /actions/jobs/<id>, ou None."""
    if not isinstance(job_json, dict):
        return None
    name = job_json.get("name")
    return name if isinstance(name, str) and name else None


def find_job(attempt1_jobs, name):
    return next((j for j in attempt1_jobs if j.get("name") == name), None)


def classify_failure(job):
    """(fase, passo) da falha do job da tentativa 1: fase e' 'prep', 'teste'
    ou 'desconhecida'. Regra (RERUN-GUARD-CANCELLED-PREP, decisao do lider de
    19/12/2026):
    1. passo ate' o marco de preparo com conclusao 'failure' OU 'cancelled' ->
       'prep'. Cancelado no preparo permite 1 reexecucao, inclusive o
       cancelamento manual: a API do GitHub nao distingue timeout de
       cancelamento manual, e isso e' aceito. Falha de passo `if: always()`
       depois do marco e' cascata e nao muda a fase.
    2. sem passo de preparo decisivo, falha de passo DEPOIS do marco -> 'teste'
       (falha de teste nao se reexecuta).
    3. so' cancelado depois do marco -> 'desconhecida': quem decide e' o
       fail-fast (_fail_fast, chamado por decide()).
    """
    steps = job.get("steps") or []
    marker = next((s for s in steps if s.get("name") == PREP_MARKER), None)
    if marker is None:
        return "desconhecida", f"job sem o passo marco {PREP_MARKER!r} (nao da' para separar preparo de teste)"
    marco = marker.get("number", 0)
    decisivos = sorted(
        (s for s in steps if s.get("conclusion") in ("failure", "cancelled")),
        key=lambda s: s.get("number", 0),
    )
    if not decisivos:
        return "desconhecida", f"job com conclusao {job.get('conclusion')!r} e nenhum passo com falha ou cancelado"
    antes = [s for s in decisivos if s.get("number", 0) <= marco]
    if antes:
        return "prep", antes[0].get("name", "?")
    falhas = [s for s in decisivos if s.get("conclusion") == "failure"]
    if falhas:
        return "teste", falhas[0].get("name", "?")
    primeiro = decisivos[0]
    return "desconhecida", (
        f"cancelado depois do marco no passo {primeiro.get('name', '?')!r}: "
        f"so' o fail-fast de um vizinho de preparo permite (_fail_fast)"
    )


def _quando(job, campo):
    """Instante ISO-8601 (UTC, sufixo Z) do job, ou None se ilegivel."""
    valor = job.get(campo)
    if not isinstance(valor, str):
        return None
    try:
        return datetime.datetime.fromisoformat(valor.replace("Z", "+00:00"))
    except ValueError:
        return None


def _fail_fast(cancelado, pool):
    """(ok, motivo) para um job `cancelado` (conclusao 'cancelled', sem passo com
    falha) contra o conjunto `pool` de jobs da tentativa 1 que contam (sem o
    cancelado). A assinatura do fail-fast tem tres condicoes juntas:
    (a) ha' pelo menos uma falha de fato (failure ou timed_out) no pool;
    (b) TODAS as falhas de fato sao de PREPARO (mesmo classify_failure);
    (c) o cancelado nao concluiu antes da primeira falha de preparo."""
    falhas = [j for j in pool if j.get("conclusion") in ("failure", "timed_out")]
    if not falhas:
        return False, "(a) nenhum job falhou de fato na tentativa 1: cancelado sem falha que o causasse"
    marcadas = []
    for falha in falhas:
        fase, passo = classify_failure(falha)
        if fase != "prep":
            return False, f"(b) o job {falha.get('name')!r} falhou fora do preparo ({fase}: {passo})"
        marcadas.append((falha, passo))
    horarios = [(_quando(falha, "completed_at"), falha, passo) for falha, passo in marcadas]
    if not horarios:
        # guarda explicita de (a), antes do min(): sem falha de fato, a recusa e' por mensagem
        return False, "(a) nenhum job falhou de fato na tentativa 1: cancelado sem falha que o causasse"
    quando_cancelado = _quando(cancelado, "completed_at")
    if quando_cancelado is None or any(hora is None for hora, _, _ in horarios):
        return False, "(c) horario de conclusao ilegivel: nao se confirma a ordem do fail-fast"
    primeira_hora, primeira, primeiro_passo = min(horarios, key=lambda t: t[0])
    if quando_cancelado < primeira_hora:
        return False, (
            f"(c) o cancelado concluiu antes da primeira falha de preparo "
            f"({primeira.get('name')!r}, passo {primeiro_passo!r})"
        )
    return True, f"o job {primeira.get('name')!r} falhou em preparo no passo {primeiro_passo!r} e o cancelado concluiu depois dela"


def _others_failed_only_in_prep(attempt1_jobs, this_job):
    """(ok, motivo): existe pelo menos um OUTRO job que falhou de fato na
    tentativa 1, e TODAS essas falhas sao de preparo. Um vizinho CANCELADO conta
    so' se tiver a assinatura do fail-fast (_fail_fast) contra as falhas de fato
    dos outros jobs, sem contar este job (que decide)."""
    outros = [j for j in attempt1_jobs if j is not this_job and j.get("conclusion") in ("failure", "cancelled", "timed_out")]
    falharam = [j for j in outros if j.get("conclusion") in ("failure", "timed_out")]
    cancelados = [j for j in outros if j.get("conclusion") == "cancelled"]
    if not falharam:
        return False, "(a) nenhum outro job falhou de fato na tentativa 1 - a falha de teste deste job e' dele"
    for outro in falharam:
        fase, passo = classify_failure(outro)
        if fase != "prep":
            return False, f"(b) o job {outro.get('name')!r} tambem falhou na tentativa 1 fora do preparo ({fase}: {passo})"
    for cancelado in cancelados:
        fase, passo = classify_failure(cancelado)
        if fase == "prep":
            continue
        if fase == "teste":
            return False, f"(b) o job {cancelado.get('name')!r} foi cancelado com falha de teste ({passo})"
        pool = [j for j in attempt1_jobs if j is not this_job and j is not cancelado]
        ok, motivo = _fail_fast(cancelado, pool)
        if not ok:
            return False, f"o job {cancelado.get('name')!r} foi cancelado sem assinatura de fail-fast: {motivo}"
    return True, f"{len(falharam)} outro(s) job(s) falharam so' em preparo, e os cancelados seguem o fail-fast"


def decide(attempt, attempt1_jobs, job_name, derivado=False):
    """(permite, mensagem). attempt1_jobs: lista de jobs da tentativa 1 ou
    None quando a API nao respondeu com jobs. `derivado`: o job tem `needs:`
    (RERUN_DERIVADO=1) - roda so' porque outras pernas passaram, entao a
    falha dele em TESTE segue se as outras falharam so' em preparo (I1)."""
    if not isinstance(attempt, int) or attempt < 1:
        return False, f"github.run_attempt invalido: {attempt!r}"
    if attempt == 1:
        return True, "tentativa 1: nada a checar"
    if attempt >= 3:
        return False, f"tentativa {attempt}: no maximo uma reexecucao (D-A4)"
    if not attempt1_jobs:
        return False, "resposta vazia da API para a tentativa 1 - nao se reexecuta sem saber por que falhou"
    job = find_job(attempt1_jobs, job_name)
    if job is None:
        return False, f"job {job_name!r} nao encontrado na tentativa 1 - nao se reexecuta sem saber por que falhou"
    # The other derived jobs are no evidence, for or against: their failure repeats the one of the legs.
    attempt1_jobs = [j for j in attempt1_jobs if j is job or not e_derivado(j.get("name") or "")]
    if job.get("conclusion") in ("success", "skipped"):
        return True, f"job {job_name!r} nao falhou na tentativa 1 ({job.get('conclusion')})"
    fase, passo = classify_failure(job)
    if fase == "prep":
        return True, f"falha de INFRAESTRUTURA na tentativa 1 (passo de preparo {passo!r}): reexecucao permitida"
    if fase == "desconhecida" and job.get("conclusion") == "cancelled":
        pool = [j for j in attempt1_jobs if j is not job]
        ok, motivo = _fail_fast(job, pool)
        if ok:
            return True, f"job {job_name!r} cancelado pelo fail-fast na tentativa 1: {motivo}; reexecucao permitida"
        return False, f"job {job_name!r} cancelado na tentativa 1 sem a assinatura do fail-fast: {motivo} (D-A4)"
    if fase == "teste" and derivado:
        ok, motivo = _others_failed_only_in_prep(attempt1_jobs, job)
        if ok:
            return True, (
                f"job derivado (needs:) falhou em TESTE na tentativa 1 (passo {passo!r}), mas {motivo}: "
                f"a falha veio das pernas de preparo, reexecucao permitida"
            )
        return False, (
            f"falha de TESTE na tentativa 1 (passo {passo!r}) num job derivado, e {motivo} - "
            f"a segunda falha e' tratada como real (D-A4)"
        )
    if fase == "teste":
        return False, (
            f"falha de TESTE na tentativa 1 (passo {passo!r}): a segunda falha e' tratada como real, "
            f"e falha de teste nao se reexecuta (D-A4)"
        )
    return False, f"falha nao classificavel na tentativa 1: {passo}"


# --- rede (injetavel) -------------------------------------------------


def http_get_json(url, token):
    request = urllib.request.Request(url, headers={
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28",
    })
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            return json.loads(response.read().decode("utf-8"))
    except (urllib.error.URLError, ValueError, OSError):
        return None


def fetch_attempt1_jobs(api, repo, run_id, fetch):
    """Todas as paginas de jobs da tentativa 1, ou None se a API falhou."""
    jobs = []
    for page in range(1, 11):
        data = fetch(f"{api}/repos/{repo}/actions/runs/{run_id}/attempts/1/jobs?per_page=100&page={page}")
        if not isinstance(data, dict) or not isinstance(data.get("jobs"), list):
            return None
        jobs.extend(data["jobs"])
        if len(jobs) >= data.get("total_count", 0) or not data["jobs"]:
            break
    return jobs


def run_guard(env, fetch):
    """Devolve (rc, mensagem). `fetch(url)` -> JSON ou None."""
    try:
        attempt = int(env.get("GITHUB_RUN_ATTEMPT", ""))
    except ValueError:
        return 1, f"{SCRIPT_NAME}: GITHUB_RUN_ATTEMPT ausente ou nao numerico"
    if attempt == 1 or attempt >= 3:
        permite, msg = decide(attempt, None, None)
        return (0 if permite else 1), f"{SCRIPT_NAME}: {msg}"
    api = env.get("GITHUB_API_URL", "https://api.github.com")
    repo, run_id, check_run_id = env.get("GITHUB_REPOSITORY"), env.get("GITHUB_RUN_ID"), env.get("RERUN_CHECK_RUN_ID")
    if not (repo and run_id and check_run_id):
        return 1, f"{SCRIPT_NAME}: GITHUB_REPOSITORY/GITHUB_RUN_ID/RERUN_CHECK_RUN_ID ausente - nao se reexecuta sem saber qual job e' este"
    name = job_name_from_response(fetch(f"{api}/repos/{repo}/actions/jobs/{check_run_id}"))
    if name is None:
        return 1, f"{SCRIPT_NAME}: nao foi possivel ler o nome deste job pela API - nao se reexecuta sem saber qual job e' este"
    derivado = env.get("RERUN_DERIVADO") == "1"
    permite, msg = decide(attempt, fetch_attempt1_jobs(api, repo, run_id, fetch), name, derivado)
    return (0 if permite else 1), f"{SCRIPT_NAME}: {msg}"


# --- autoteste com respostas REAIS gravadas ----------------------------


def _load(name):
    with open(os.path.join(FIXTURES, name), "r", encoding="utf-8") as handle:
        return json.load(handle)


def _check(nome, condicao, detalhe=""):
    print(f"selftest: {nome} {'OK' if condicao else 'FALHOU'}" + ("" if condicao else f" - {detalhe}"))
    return condicao


def _jobs_named(data, prefix):
    return next(j for j in data["jobs"] if j["name"].startswith(prefix))


def _mut_prep_failure(data, prefix, so_a_primeira=False):
    """MUTACAO do arquivo real: o job falha no checkout (passo 2, preparo). No
    real os passos seguintes com `if: !cancelled()` RODAM e FALHAM (I2, CTO
    29/09) - entao todo passo seguinte que nao seja pos-processamento vira
    'failure' tambem (a menos que so_a_primeira)."""
    novo = json.loads(json.dumps(data))
    job = _jobs_named(novo, prefix)
    job["conclusion"] = "failure"
    for passo in job["steps"]:
        if passo["number"] == 2:
            passo["conclusion"] = "failure"
        elif passo["number"] > 2 and passo["name"] != "Complete job" and not passo["name"].startswith("Post "):
            passo["conclusion"] = "skipped" if so_a_primeira else "failure"
    return novo


def _mut_test_failure(data, prefix, passo_nome):
    """MUTACAO do arquivo real: o job falha no passo `passo_nome` (depois do marco)."""
    novo = json.loads(json.dumps(data))
    job = _jobs_named(novo, prefix)
    job["conclusion"] = "failure"
    for passo in job["steps"]:
        if passo["name"] == passo_nome:
            passo["conclusion"] = "failure"
    return novo


def selftest_main():
    real = _load("run36523231561_attempt1_jobs.json")
    lint_win = _jobs_named(real, "Windows - Lint")["name"]
    lint_lnx = _jobs_named(real, "Lint (Fedora")["name"]
    jobs = real["jobs"]
    controles = [
        _check("tentativa 1 permite", decide(1, None, None)[0]),
        _check("tentativa 3 reprova", not decide(3, jobs, lint_lnx)[0]),
        _check("tentativa 4 reprova", not decide(4, jobs, lint_lnx)[0]),
        _check("tentativa 0/invalida reprova", not decide(0, jobs, lint_lnx)[0] and not decide(None, jobs, lint_lnx)[0]),
    ]
    permite, msg = decide(2, jobs, lint_win)
    controles.append(_check(
        "tentativa 2, falha de TESTE real (windows-lint, passo 8) reprova, citando o passo",
        (not permite) and "Prova - compile_commands.json" in msg, msg))
    controles.append(_check("tentativa 2, job que passou na tentativa 1 (real) permite", decide(2, jobs, lint_lnx)[0]))
    mut = _mut_prep_failure(real, "Windows - Lint")
    permite, msg = decide(2, mut["jobs"], lint_win)
    controles.append(_check("tentativa 2, falha de PREPARO (checkout; mutacao do arquivo real) permite", permite and "INFRAESTRUTURA" in msg, msg))
    controles.append(_check("tentativa 2, resposta 404 REAL da API reprova",
                            not decide(2, fetch_attempt1_jobs("A", "r", "1", lambda u: _load("run36523231561_attempt9_jobs_vazio.json")), lint_lnx)[0]))
    controles.append(_check("tentativa 2, lista vazia (mutacao) reprova", not decide(2, [], lint_lnx)[0]))
    controles.append(_check("tentativa 2, job inexistente na tentativa 1 reprova", not decide(2, jobs, "Job que nao existe")[0]))
    sem_marco = json.loads(json.dumps(mut))
    for passo in _jobs_named(sem_marco, "Windows - Lint")["steps"]:
        if passo["name"] == PREP_MARKER:
            passo["name"] = "Outro nome"
    controles.append(_check("tentativa 2, job sem o marco (mutacao) reprova", not decide(2, sem_marco["jobs"], lint_win)[0]))
    controles.append(_check("nome do job pela API (resposta real de /actions/jobs/<id>)",
                            job_name_from_response(_load("job109260499103.json")) == lint_win))
    controles.append(_check("nome do job: 404 REAL nao da' nome", job_name_from_response(_load("run36523231561_attempt9_jobs_vazio.json")) is None))
    controles.append(_check(
        "I2: a PRIMEIRA falha decide (checkout falha, os passos seguintes tambem falham) permite",
        decide(2, _mut_prep_failure(real, "Windows - Lint")["jobs"], lint_win)[0]))
    controles.append(_check(
        "I2: so' o checkout falhou (o resto skipped) tambem permite",
        decide(2, _mut_prep_failure(real, "Windows - Lint", so_a_primeira=True)["jobs"], lint_win)[0]))
    controles.extend(_selftest_derivado(real))
    controles.extend(_selftest_fail_fast())
    controles.extend(_selftest_cancelado_preparo())
    controles.extend(_selftest_cancelado_preparo_sem_vizinho())
    controles.extend(_selftest_outro_derivado())
    controles.extend(_selftest_run_guard(real, lint_win))
    if not all(controles):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controles)} controles OK")


F47_FIXTURE = "run47628225738_attempt1_jobs.json"
F47_ARCH = "Arch - estatico"
F47_CANCELADO = "Ubuntu - estatico"
F47_LINT = "Lint (Fedora - clang-format, clang-tidy, cppcheck)"
F47_CANCELADOS = [
    "Arch - compartilhado", "Ubuntu - compartilhado", "Ubuntu - estatico",
    "CachyOS - compartilhado", "Fedora (primario) - estatico", "CachyOS - estatico",
]


def _mut_arch_sem_falha(data):
    """MUTACAO do arquivo real: o unico job que falhou passa a success (o run
    cancelado sem nenhuma falha em lugar nenhum)."""
    novo = json.loads(json.dumps(data))
    _jobs_named(novo, F47_ARCH)["conclusion"] = "success"
    return novo


def _mut_arch_falha_de_teste(data):
    """MUTACAO do arquivo real: o Arch falha num passo de TESTE (depois do
    marco), e o passo de preparo volta a success. Cancelado ao lado de falha de teste."""
    novo = json.loads(json.dumps(data))
    job = _jobs_named(novo, F47_ARCH)
    for passo in job["steps"]:
        if passo["number"] == 3:
            passo["conclusion"] = "success"
        if passo["name"] == "Inventario de paridade (estatico)":
            passo["conclusion"] = "failure"
    return novo


def _mut_cancelado_antes(data, prefix):
    """MUTACAO do arquivo real: o cancelado conclui ANTES da falha de preparo."""
    novo = json.loads(json.dumps(data))
    _jobs_named(novo, prefix)["completed_at"] = "2026-12-06T08:32:00Z"
    return novo


def _mut_add_passo_de_teste(data, prefix):
    """MUTACAO do arquivo real: o job `prefix` falha num passo de TESTE (um
    passo novo, depois do marco) - e' a falha derivada que decide o caso."""
    novo = json.loads(json.dumps(data))
    job = _jobs_named(novo, prefix)
    job["conclusion"] = "failure"
    numero = max(passo["number"] for passo in job["steps"]) + 1
    job["steps"].append({"number": numero, "name": "Teste simulado (MUTACAO)", "status": "completed", "conclusion": "failure"})
    return novo


def _mut_passo_de_teste_cancelado(data, prefix):
    """MUTACAO do arquivo real, in-place: o job `prefix` continua 'cancelled', mas
    ganha um passo de TESTE falho depois do marco (cancelado ao lado de falha de teste)."""
    job = _jobs_named(data, prefix)
    numero = max(passo["number"] for passo in job["steps"]) + 1
    job["steps"].append({"number": numero, "name": "Teste simulado (MUTACAO)", "status": "completed", "conclusion": "failure"})
    return data


def _selftest_fail_fast():
    """F1 (06/12/2026, run 47628225738, tentativa 1, `gh api`, fixtura real): o job
    cancelado pelo fail-fast, com uma falha de PREPARO vizinha ANTES do cancelamento,
    permite a tentativa 2. Condicoes (a) ha' falha de fato, (b) todas as falhas de
    fato sao de preparo, (c) o cancelado nao concluiu antes da primeira delas.
    Os negativos sao MUTACOES do arquivo real, marcadas como tal."""
    real = _load(F47_FIXTURE)
    jobs = real["jobs"]
    cancelados = [j["name"] for j in jobs if j.get("conclusion") == "cancelled"]
    permite, msg = decide(2, jobs, F47_CANCELADO)
    controles = [
        _check("F1 REAL: cancelado pelo fail-fast (Ubuntu - estatico), falha de preparo vizinha antes, permite",
               permite, msg),
        _check("F1 REAL: a mensagem de permissao diz o job e o passo de preparo que falhou",
               F47_ARCH in msg and "Checkout de bootstrap" in msg, msg),
        _check("F1 REAL: os seis cancelados do run 47628225738 permitem",
               len(cancelados) == 6 and all(decide(2, jobs, n)[0] for n in F47_CANCELADOS), str(cancelados)),
        _check("F1 REAL: tentativa 3 continua reprovando, mesmo com a assinatura",
               not decide(3, jobs, F47_CANCELADO)[0]),
    ]
    sem_falha = _mut_arch_sem_falha(real)
    p, m = decide(2, sem_falha["jobs"], F47_CANCELADO)
    controles.append(_check("F1 MUTACAO (a): run inteiro cancelado sem falha em lugar nenhum reprova, citando (a)",
                            (not p) and "(a)" in m, m))
    teste = _mut_arch_falha_de_teste(real)
    p, m = decide(2, teste["jobs"], F47_CANCELADO)
    controles.append(_check("F1 MUTACAO (b): cancelado ao lado de falha de TESTE em outro job reprova, citando (b)",
                            (not p) and "(b)" in m, m))
    antes = _mut_cancelado_antes(real, F47_CANCELADO)
    p, m = decide(2, antes["jobs"], F47_CANCELADO)
    controles.append(_check("F1 MUTACAO (c): cancelado que concluiu ANTES da falha de preparo reprova, citando (c)",
                            (not p) and "(c)" in m, m))
    controles.append(_check("F1 controle: resposta vazia da API continua reprovando",
                            not decide(2, [], F47_CANCELADO)[0]))
    # derivado (RERUN_DERIVADO=1): o vizinho cancelado conta como preparo se (b) e (c) valerem para ele
    lint = _mut_add_passo_de_teste(real, F47_LINT)
    p, m = decide(2, lint["jobs"], F47_LINT, derivado=True)
    controles.append(_check("F1 DERIVADO REAL: job derivado com falha de teste, vizinhos cancelados pelo fail-fast, permite",
                            p, m))
    lint_sem = _mut_add_passo_de_teste(sem_falha, F47_LINT)
    p, m = decide(2, lint_sem["jobs"], F47_LINT, derivado=True)
    controles.append(_check("F1 DERIVADO MUTACAO: so' cancelados, nenhuma falha de fato no run, reprova",
                            not p, m))
    lint_teste = _mut_add_passo_de_teste(teste, F47_LINT)
    p, m = decide(2, lint_teste["jobs"], F47_LINT, derivado=True)
    controles.append(_check("F1 DERIVADO MUTACAO: vizinho cancelado ao lado de falha de TESTE reprova, citando (b)",
                            (not p) and "(b)" in m, m))
    lint_antes = _mut_cancelado_antes(lint, F47_CANCELADO)
    p, m = decide(2, lint_antes["jobs"], F47_LINT, derivado=True)
    controles.append(_check("F1 DERIVADO MUTACAO: vizinho cancelado ANTES da falha de preparo reprova, citando (c)",
                            (not p) and "(c)" in m, m))
    # r2 (revisao r1): o vizinho cancelado com falha de TESTE tem de nomear (b).
    cancelado_teste = _mut_add_passo_de_teste(real, F47_LINT)
    _mut_passo_de_teste_cancelado(cancelado_teste, F47_CANCELADO)
    p, m = decide(2, cancelado_teste["jobs"], F47_LINT, derivado=True)
    controles.append(_check("F1 DERIVADO MUTACAO r2: vizinho cancelado com falha de TESTE reprova, citando (b)",
                            (not p) and "(b)" in m, m))
    # r2 (revisao r1): sem falha de fato no pool, a guarda de (a) recusa com mensagem, sem excecao.
    p, m = _fail_fast(_jobs_named(real, F47_CANCELADO), [])
    controles.append(_check("F1 r2 (a) sem horario: pool sem falha devolve recusa citando (a), sem excecao",
                            (not p) and m.startswith("(a)"), m))
    return controles


def _selftest_derivado(real):
    """I1 (CTO 29/09): job com `needs:` (RERUN_DERIVADO=1) que falha em TESTE so'
    porque uma perna falhou no preparo segue na tentativa 2; qualquer outra
    falha de teste, ou nenhuma outra falha, reprova. Mutacoes dos arquivos reais."""
    parity = _jobs_named(real, "Paridade")["name"]
    fedora = _jobs_named(real, "Fedora (primario) - compartilhado")
    # perna Fedora falha em "Instalar toolchain" (preparo, passo 4) e o parity
    # falha em "Separar e unir inventarios por sistema" (passo 5, depois do marco).
    # O run real tem 3 pernas Windows vermelhas (teste): a mutacao as CURA para
    # isolar o cenario (so' a perna Fedora falha, em preparo).
    curado = _heal(real)
    base = _mut_test_failure(curado, "Paridade", "Separar e unir inventarios por sistema")
    for passo in _jobs_named(base, "Fedora (primario) - compartilhado")["steps"]:
        if passo["name"] == "Instalar toolchain":
            passo["conclusion"] = "failure"
    _jobs_named(base, "Fedora (primario) - compartilhado")["conclusion"] = "failure"
    outra_teste = json.loads(json.dumps(base))  # + a perna Windows Sanitizer com a falha de TESTE REAL de volta
    real_win = _jobs_named(real, "Windows - Sanitizer")
    outra_teste["jobs"] = [real_win if j["name"] == real_win["name"] else j for j in outra_teste["jobs"]]
    so_parity = _mut_test_failure(curado, "Paridade", "Separar e unir inventarios por sistema")
    _selftest_derivado.cenario = (base, parity)
    return [
        _check("I1: derivado + so' pernas com falha de PREPARO segue",
               decide(2, base["jobs"], parity, derivado=True)[0]),
        _check("I1: derivado + outra perna com falha de TESTE (Windows Sanitizer, real) reprova",
               not decide(2, outra_teste["jobs"], parity, derivado=True)[0]),
        _check("I1: derivado, sozinho a falhar em teste (nenhuma outra falha) reprova",
               not decide(2, so_parity["jobs"], parity, derivado=True)[0]),
        _check("I1: NAO derivado nao ganha a excecao (mesma resposta, derivado=False) reprova",
               not decide(2, base["jobs"], parity, derivado=False)[0]),
        # F1 (06/12) mudou a FORMA deste controle, nao a forca: a perna cancelada so'
        # passa com uma falha de PREPARO vizinha antes dela (ver _selftest_fail_fast).
        # Sem nenhuma falha de preparo no run, a perna cancelada continua reprovando.
        _check("I1: outra perna cancelada, sem falha de preparo vizinha, nao conta como preparo (reprova, (a))",
               (lambda p, m: (not p) and "(a)" in m)(*decide(2, _cancel(so_parity, "Arch - compartilhado")["jobs"], parity, derivado=True))),
    ]


def _heal(data):
    """MUTACAO do arquivo real: todo job/passo com falha vira success."""
    novo = json.loads(json.dumps(data))
    for job in novo["jobs"]:
        if job.get("conclusion") == "failure":
            job["conclusion"] = "success"
        for passo in job.get("steps", []):
            if passo.get("conclusion") in ("failure", "skipped"):
                passo["conclusion"] = "success"
    return novo


def _cancel(data, prefix):
    novo = json.loads(json.dumps(data))
    _jobs_named(novo, prefix)["conclusion"] = "cancelled"
    return novo


def _selftest_run_guard(real, lint_win):
    """A costura de ponta a ponta (run_guard), com `fetch` servindo as
    respostas gravadas."""
    base = {"GITHUB_REPOSITORY": "petrinhu/GlintFx", "GITHUB_RUN_ID": "36523231561", "RERUN_CHECK_RUN_ID": "109260499103"}
    job = _load("job109260499103.json")

    def servir(tentativa1):
        def fetch(url):
            return job if "/actions/jobs/" in url else tentativa1
        return fetch
    rc1, _ = run_guard({**base, "GITHUB_RUN_ATTEMPT": "1"}, lambda u: None)
    rc3, _ = run_guard({**base, "GITHUB_RUN_ATTEMPT": "3"}, lambda u: None)
    rc2t, _ = run_guard({**base, "GITHUB_RUN_ATTEMPT": "2"}, servir(real))
    rc2p, _ = run_guard({**base, "GITHUB_RUN_ATTEMPT": "2"}, servir(_mut_prep_failure(real, "Windows - Lint")))
    rc2x, _ = run_guard({**base, "GITHUB_RUN_ATTEMPT": "2"}, lambda u: None)
    rc2s, _ = run_guard({"GITHUB_RUN_ATTEMPT": "2"}, servir(real))
    rcbad, _ = run_guard({**base, "GITHUB_RUN_ATTEMPT": "abc"}, servir(real))
    base_derivada, parity = _selftest_derivado.cenario
    pj = {"name": parity}
    fetch_d = lambda u: pj if "/actions/jobs/" in u else base_derivada
    rcd1, _ = run_guard({**base, "GITHUB_RUN_ATTEMPT": "2", "RERUN_DERIVADO": "1"}, fetch_d)
    rcd0, _ = run_guard({**base, "GITHUB_RUN_ATTEMPT": "2"}, fetch_d)
    return [
        _check("run_guard: job derivado (RERUN_DERIVADO=1) com so' preparo nas outras pernas rc=0", rcd1 == 0),
        _check("run_guard: o mesmo cenario SEM RERUN_DERIVADO rc=1", rcd0 == 1),
        _check("run_guard: tentativa 1 rc=0", rc1 == 0),
        _check("run_guard: tentativa 3 rc=1", rc3 == 1),
        _check("run_guard: tentativa 2 + falha de teste real rc=1", rc2t == 1),
        _check("run_guard: tentativa 2 + falha de preparo (mutacao) rc=0", rc2p == 0),
        _check("run_guard: tentativa 2 + API sem resposta rc=1", rc2x == 1),
        _check("run_guard: tentativa 2 sem repositorio/job no ambiente rc=1", rc2s == 1),
        _check("run_guard: GITHUB_RUN_ATTEMPT nao numerico rc=1", rcbad == 1),
    ]


CANC_FIXTURE = "run50441296408_attempt1_cancelado_preparo.json"
CANC_ALVO = "Clang (Fedora - segundo compilador, compartilhado)"
CANC_FALHA = "Clang (Fedora - segundo compilador, estatico)"


def _mut_nenhuma_falha(data):
    """MUTACAO do arquivo real: nenhum job nem passo falha em lugar nenhum (o
    cancelado fica 'cancelled' sem falha de preparo vizinha e sem cascata)."""
    novo = json.loads(json.dumps(data))
    for job in novo["jobs"]:
        if job["conclusion"] == "failure":
            job["conclusion"] = "success"
        for passo in job["steps"]:
            if passo["conclusion"] == "failure":
                passo["conclusion"] = "success"
    return novo


def _selftest_cancelado_preparo():
    """F2 (19/12/2026, PR #151, run 50441296408, tentativa 1, `gh api`, fixtura
    recortada do real): o job cancelado pelo fail-fast NO PREPARO ('Instalar
    toolchain' cancelado) tem um passo DEPOIS do marco, 'Relatorio do oraculo'
    (if: always()), que roda sem o snapshot e falha - cascata do cancelamento,
    nao falha de teste. Decisao do lider de 19/12/2026: cancelado no preparo
    permite (infraestrutura), e a cascata depois do marco nao vira teste.
    Os negativos de teste sao MUTACOES do arquivo real, marcadas."""
    real = _load(CANC_FIXTURE)
    jobs = real["jobs"]
    permite, msg = decide(2, jobs, CANC_ALVO)
    controles = [
        _check("F2 REAL: cancelado no preparo, falha de cascata depois do marco (oraculo, always()), permite",
               permite, msg),
        _check("F2 REAL: a mensagem diz INFRAESTRUTURA e nomeia o passo de preparo cancelado, nao um passo de teste",
               "INFRAESTRUTURA" in msg and "Instalar toolchain" in msg and "TESTE" not in msg, msg),
        _check("F2 REAL: tentativa 3 continua reprovando, mesmo com a assinatura",
               not decide(3, jobs, CANC_ALVO)[0]),
        _check("F2 REAL: o mesmo cenario como job derivado (RERUN_DERIVADO=1) tambem permite",
               decide(2, jobs, CANC_ALVO, derivado=True)[0]),
    ]
    p, m = decide(2, _mut_nenhuma_falha(real)["jobs"], CANC_ALVO)
    controles.append(_check("F2 (decisao do lider de 19/12/2026): cancelamento manual no preparo, sem falha nenhuma no run, permite",
                            p and "INFRAESTRUTURA" in m, m))
    falha_estatico = _mut_nenhuma_falha(real)
    _jobs_named(falha_estatico, CANC_FALHA)["conclusion"] = "failure"
    _jobs_named(falha_estatico, CANC_FALHA)["steps"][3]["conclusion"] = "failure"
    p, m = decide(2, falha_estatico["jobs"], CANC_ALVO)
    controles.append(_check("F2 controle: com a falha de preparo do estatico de volta, o mesmo cancelado volta a permitir",
                            p, m))
    antes = json.loads(json.dumps(real))
    _jobs_named(antes, CANC_ALVO)["completed_at"] = "2026-12-19T04:58:05Z"
    p, m = decide(2, antes["jobs"], CANC_ALVO)
    controles.append(_check("F2 controle (c): cancelado no preparo permite mesmo concluindo antes do vizinho (a ordem so' vale depois do marco)",
                            p and "INFRAESTRUTURA" in m, m))
    teste = json.loads(json.dumps(real))
    _jobs_named(teste, CANC_FALHA)["steps"][3]["conclusion"] = "success"
    for passo in _jobs_named(teste, CANC_FALHA)["steps"]:
        if passo["number"] == 20:
            passo["conclusion"] = "failure"
    _jobs_named(teste, CANC_FALHA)["conclusion"] = "failure"
    p, m = decide(2, teste["jobs"], CANC_ALVO)
    controles.append(_check("F2 controle (b): o vizinho falhou em TESTE (passo 20), mas o cancelado e' de preparo: permite (a falha do vizinho nao e' deste job)",
                            p and "INFRAESTRUTURA" in m, m))
    cancel_teste = json.loads(json.dumps(real))
    for passo in _jobs_named(cancel_teste, CANC_ALVO)["steps"]:
        if passo["number"] == 5:
            passo["conclusion"] = "success"
        if passo["number"] == 16:
            passo["conclusion"] = "cancelled"
    p, m = decide(2, cancel_teste["jobs"], CANC_ALVO)
    controles.append(_check("F2 MUTACAO (GL-47): cancelado DEPOIS do marco (no build) com falha de teste nao vira cascata: reprova como TESTE",
                            (not p) and "TESTE" in m, m))
    proprio = json.loads(json.dumps(real))
    _jobs_named(proprio, CANC_ALVO)["steps"][3]["conclusion"] = "failure"
    p, m = decide(2, proprio["jobs"], CANC_ALVO)
    controles.append(_check("F2 controle: falha PROPRIA de preparo do cancelado (passo 4) segue como INFRAESTRUTURA",
                            p and "INFRAESTRUTURA" in m, m))
    return controles


SEM_VIZINHO_FIXTURE = "run37832462804_attempt1_cancelado_preparo_sem_vizinho.json"
SEM_VIZINHO_ALVO = "Gitleaks (scan de segredo)"


def _selftest_cancelado_preparo_sem_vizinho():
    """F3 (RERUN-GUARD-CANCELLED-PREP, D-W8-108, run 37832462804, tentativa 1,
    `gh api`, resposta real sem edicao): o job cancelado no PREPARO ('Instalar
    gitleaks' cancelado) sem nenhum job falho no run. Pela regra nova, o primeiro
    passo com conclusao failure OU cancelled decide a fase: cancelado no preparo
    permite; cancelado depois do marco reprova; nenhum passo falho/cancelado
    reprova. A falha de TESTE segue recusada. Os negativos sao MUTACOES marcadas."""
    real = _load(SEM_VIZINHO_FIXTURE)
    jobs = real["jobs"]
    permite, msg = decide(2, jobs, SEM_VIZINHO_ALVO)
    controles = [
        _check("F3 REAL: cancelado no preparo (Instalar gitleaks), sem falha no run, permite",
               permite, msg),
        _check("F3 REAL: a mensagem nomeia o passo de preparo cancelado, como INFRAESTRUTURA",
               "Instalar gitleaks" in msg and "INFRAESTRUTURA" in msg, msg),
        _check("F3 REAL: tentativa 3 continua reprovando, mesmo com o cancelado de preparo",
               not decide(3, jobs, SEM_VIZINHO_ALVO)[0]),
    ]
    depois = json.loads(json.dumps(real))
    alvo = _jobs_named(depois, SEM_VIZINHO_ALVO)
    for passo in alvo["steps"]:
        if passo["number"] in (3, 5):
            passo["conclusion"] = "success"
        if passo["number"] == 6:
            passo["conclusion"] = "cancelled"
    p, m = decide(2, depois["jobs"], SEM_VIZINHO_ALVO)
    controles.append(_check("F3 MUTACAO (GL-47): cancelado DEPOIS do marco (gitleaks detect), sem assinatura do fail-fast, reprova, citando (a)",
                            (not p) and "(a)" in m, m))
    falha_teste = json.loads(json.dumps(depois))
    _jobs_named(falha_teste, SEM_VIZINHO_ALVO)["conclusion"] = "failure"
    for passo in _jobs_named(falha_teste, SEM_VIZINHO_ALVO)["steps"]:
        if passo["number"] == 6:
            passo["conclusion"] = "failure"
    p, m = decide(2, falha_teste["jobs"], SEM_VIZINHO_ALVO)
    controles.append(_check("F3 MUTACAO: falha de TESTE no passo gitleaks detect (nao cancelado) reprova, sem reexecucao",
                            (not p) and "TESTE" in m, m))
    nada = json.loads(json.dumps(real))
    alvo = _jobs_named(nada, SEM_VIZINHO_ALVO)
    alvo["conclusion"] = "cancelled"
    for passo in alvo["steps"]:
        if passo["conclusion"] in ("cancelled", "skipped", "failure"):
            passo["conclusion"] = "success"
    p, m = decide(2, nada["jobs"], SEM_VIZINHO_ALVO)
    controles.append(_check("F3 MUTACAO: job cancelado sem nenhuma falha no run reprova, citando (a)",
                            (not p) and "(a)" in m, m))
    return controles


DERIVADOS_FIXTURE = "run52295123212_attempt1_derivados.json"
_JOB_DO_CI_RE = re.compile(r"(?ms)^  [\w-]+:\n(.*?)(?=^  \S|\Z)")


def _nomes_derivados_do_ci():
    """The `name:` of each ci.yml job whose guard step carries RERUN_DERIVADO: "1"."""
    raiz = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    with open(os.path.join(raiz, ".github", "workflows", "ci.yml"), "r", encoding="utf-8") as handle:
        texto = handle.read()
    blocos = [b for b in _JOB_DO_CI_RE.findall(texto[texto.index("\njobs:\n"):]) if re.search(r'(?m)^ +RERUN_DERIVADO: "1"$', b)]
    return [re.search(r"(?m)^    name: (.+)$", b).group(1).strip() for b in blocos]


def _selftest_outro_derivado():
    """F4 (28/12/2026, run 52295123212, tentativa 1, `gh api`, recorte real): o Arch caiu no preparo, e o parity e o
    final, os dois derivados, falharam por causa dele. A falha de um nao e' prova contra o outro."""
    real = _load(DERIVADOS_FIXTURE)
    parity, final = (_jobs_named(real, p)["name"] for p in ("Paridade", "Final"))
    dois = [(parity, "parity"), (final, "final")]
    arch_teste = json.loads(json.dumps(real))
    _jobs_named(arch_teste, "Arch")["steps"][2]["conclusion"] = "success"  # Instalar toolchain; sobram as falhas depois do marco
    sem_arch = json.loads(json.dumps(real))
    sem_arch["jobs"].remove(_jobs_named(sem_arch, "Arch"))
    cancelado = _mut_passo_de_teste_cancelado(_cancel(real, "Ubuntu"), "Ubuntu")
    _jobs_named(cancelado, "Ubuntu")["steps"][-1]["conclusion"] = "cancelled"
    controles = []
    for nome, curto in dois:
        p, m = decide(2, real["jobs"], nome, derivado=True)
        controles.append(_check(f"F4 REAL: {curto}, com o Arch caido no preparo e o outro derivado vermelho, permite", p, m))
        controles.append(_check(f"F4 REAL: {curto}, tentativa 3 reprova", not decide(3, real["jobs"], nome, derivado=True)[0]))
        p, m = decide(2, arch_teste["jobs"], nome, derivado=True)
        controles.append(_check(f"F4 MUTACAO: {curto}, com o Arch vermelho em TESTE, reprova, citando (b) e o Arch", (not p) and "(b) o job 'Arch" in m, m))
        p, m = decide(2, sem_arch["jobs"], nome, derivado=True)
        controles.append(_check(f"F4 MUTACAO: {curto}, so' derivados vermelhos, reprova, citando (a)", (not p) and "(a)" in m, m))
    ubuntu = _jobs_named(cancelado, "Ubuntu")["name"]
    p, m = decide(2, cancelado["jobs"], ubuntu)
    controles.append(_check("F4 MUTACAO: perna cancelada pelo fail-fast do Arch, com os derivados vermelhos, permite", p, m))
    do_ci = _nomes_derivados_do_ci()
    controles.append(_check("F4: DERIVADOS e' a lista de jobs com RERUN_DERIVADO no ci.yml",
                            bool(do_ci) and sorted(do_ci) == sorted(DERIVADOS), f"ci.yml {do_ci}, DERIVADOS {DERIVADOS}"))
    controles.append(_check("F4: nome com matriz casa por perna, e so' o nome inteiro casa",
                            e_derivado("X - parte 1/2", ("X - parte ${{ matrix.parte }}",)) and not e_derivado("Y X - parte 1/2", ("X - parte ${{ matrix.parte }}",))
                            and not e_derivado(ubuntu) and e_derivado(parity)))
    return controles


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "--selftest":
        selftest_main()
        return
    env = dict(os.environ)
    token = env.get("GH_TOKEN") or env.get("GITHUB_TOKEN", "")
    rc, msg = run_guard(env, lambda url: http_get_json(url, token))
    print(msg, file=sys.stderr if rc else sys.stdout)
    sys.exit(rc)


if __name__ == "__main__":
    main()
