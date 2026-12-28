#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_host_alerts_selftest.py - HOST-ALERT-GATE: o vermelho e o verde do
# portao (check_host_alerts.py) SO sobre registros de exemplo do diario
# (tests/tools/fixtures/host_alerts/), escritos a mao a partir dos registros
# REAIS de 13/10/2026 (o AVC c400,c612 e de outro projeto; os core dumps de
# `sh -c 'kill -SEGV $$'` sao os do exec_fixture.sh --selftest de antes). A
# prova nao gera alerta nenhum na mesa do lider (GL-09, L-50 global). Uma TABELA
# FECHADA de celulas, cada veredito escrito da regra do cabecalho do portao,
# nunca lido da saida dele. Imprime celulas e falhas, sempre (GL-40).
#
# REDESENHO (14/10/2026, D-W8-427 a D-W8-432): as celulas 45 a 57, a 60 e a 62
# rodam a MEDICAO inteira, measure() e live(), contra um hospedeiro de mentira
# (FakeHost) passado pela costura `run`/`sleep` do portao. Um tropeco
# (`no_real_process`) troca o subprocess.run de verdade por um erro durante essas
# celulas: um caminho que escape da costura reprova a celula, em vez de rodar um
# programa de verdade.
# As celulas 58 a 61 (D-W8-433) sao o caso do CI de 14/10/2026: num conteiner,
# fora do namespace de PID inicial, o core dump nao e mensuravel daqui.
# alertas-fix3 (conferencia do redesenho, D-W8-450 a D-W8-454): a celula 62 e o
# hospedeiro sem o CLI do docker com o core dump aplicavel (mede, passa e declara
# o limite; o sobrevivente M10), e a 60 confere tambem a linha do LIMITE na saida
# de live() (o sobrevivente M6).
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
import types
from contextlib import contextmanager, redirect_stdout
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_host_alerts as gate  # noqa: E402

HERE = Path(__file__).resolve().parent / "fixtures" / "host_alerts"
OURS = "s0:c7,c8"
OWN_SCOPE = "tab(4202).scope"
CONTAINER = "05c48f7f9318962edbccdf721a750a09b768040c4fd4f7b8664def569e216f04"


def quiet_verdict(avcs, dumps, mcs, cgroup, cid):
    with redirect_stdout(io.StringIO()):
        return gate.verdict(avcs, dumps, mcs, cgroup, cid)


def printed_counts(avcs, dumps, mcs, cgroup, cid):
    """As linhas de contagem que o veredito imprime (o que ele atribuiu a quem)."""
    out = io.StringIO()
    with redirect_stdout(out):
        gate.verdict(avcs, dumps, mcs, cgroup, cid)
    return [line for line in out.getvalue().splitlines() if line.startswith(("avc:", "coredump:"))]


def safe(check):
    """Uma celula que chama o que pode nao existir (o portao antes da alertas-fix1) FALHA por
    asserção, com a razao, em vez de derrubar a tabela inteira."""
    try:
        return bool(check())
    except Exception as error:  # noqa: BLE001 - a celula reprova e diz por que
        print(f"check_host_alerts_selftest: excecao na celula: {type(error).__name__}: {error}")
        return False


def quiet(call):
    with redirect_stdout(io.StringIO()):
        return call()


def facts(selinux, core, docker, audit, system, scope, cli=True, pidns=True):
    return gate.HostFacts(selinux_enabled=selinux, core_pipe_to_systemd=core, docker_cli=cli,
                          docker_image=docker, audit_readable=audit,
                          system_journal_readable=system, user_scope=scope,
                          initial_pid_namespace=pidns)


GATE_SCOPE = "glintfx-host-alert-gate-1234.scope"
APP = "/user.slice/user-1000.slice/user@1000.service/app.slice/"


def fix1_cells():
    """alertas-fix1 (revisao N3 de ddec1bbe): o prefixo do escopo (IMPORTANTE-3), o AVC sem
    categoria (IMPORTANTE-4), a leitura que falha (CRITICO-1) e o pular/reprovar/medir
    (IMPORTANTE-2). Cada veredito escrito da regra do cabecalho do portao."""
    no_mcs = gate.Avc("avc:  denied { read } scontext=unconfined_u:unconfined_r:unconfined_t:s0", "")
    return [
        ("14 escopo do pid 12345 nao e o do pid 1234 (prefixo)", safe(lambda: not gate.ours_coredump(
            gate.Coredump(APP + "glintfx-host-alert-gate-12345.scope", "", ""), GATE_SCOPE, ""))),
        ("15 o escopo exato e nosso", safe(lambda: gate.ours_coredump(
            gate.Coredump(APP + GATE_SCOPE, "", ""), GATE_SCOPE, ""))),
        ("16 conteiner cujo id so comeca igual nao e nosso", safe(lambda: not gate.ours_coredump(
            gate.Coredump("/system.slice/docker-" + CONTAINER + ".scope", "", ""), "", "05c4"))),
        ("17 AVC sem categoria: nao atribuivel, impresso, nao reprova", safe(
            lambda: quiet(lambda: gate.verdict([no_mcs], [], OURS, OWN_SCOPE, "")) == 0
            and printed_counts([no_mcs], [], OURS, OWN_SCOPE, "")[0]
            == "avc: lidos=1 nossos=0 alheios=0 nao_atribuiveis=1")),
        ("18 leitura de AVC que falhou reprova", safe(
            lambda: quiet(lambda: gate.judge(None, [], OURS, OWN_SCOPE, "")) == 1)),
        ("19 leitura de core dump que falhou reprova", safe(
            lambda: quiet(lambda: gate.judge([], None, OURS, OWN_SCOPE, "")) == 1)),
        ("20 nenhum alerta possivel: pula", safe(
            lambda: gate.plan(facts(False, False, True, True, True, True))[0] == "pular")),
        ("21 nenhum alerta possivel, mesmo sem nada para medir: pula", safe(
            lambda: gate.plan(facts(False, False, False, False, False, False))[0] == "pular")),
        ("22 SELinux, tudo presente: mede", safe(
            lambda: gate.plan(facts(True, False, True, True, False, False))[0] == "medir")),
        ("23 SELinux sem a imagem: reprova", safe(
            lambda: gate.plan(facts(True, False, False, True, True, True))[0] == "reprovar")),
        ("24 SELinux com o diario de auditoria ilegivel: reprova", safe(
            lambda: gate.plan(facts(True, False, True, False, True, True))[0] == "reprovar")),
        ("25 so core dump, sem docker: mede", safe(
            lambda: gate.plan(facts(False, True, False, False, True, True))[0] == "medir")),
        ("26 so core dump, sem o escopo: reprova", safe(
            lambda: gate.plan(facts(False, True, True, True, True, False))[0] == "reprovar")),
        ("27 so core dump, diario do sistema ilegivel: reprova", safe(
            lambda: gate.plan(facts(False, True, True, True, False, True))[0] == "reprovar")),
        ("28 os dois, tudo presente: mede", safe(
            lambda: gate.plan(facts(True, True, True, True, True, True))[0] == "medir")),
    ]


class FakeRun:
    """Um subprocess.run de mentira: por programa (argv[0]), o rc e a saida, ou a excecao."""

    def __init__(self, table):
        self.table = table

    def __call__(self, argv, **_):
        rc, out = self.table.get(argv[0], (0, ""))
        if isinstance(rc, Exception):
            raise rc
        return types.SimpleNamespace(returncode=rc, stdout=out, stderr="")


ONE = '{"MESSAGE": "um registro"}\n'
READABLE = FakeRun({"journalctl": (0, ONE), "docker": (0, ""), "systemd-run": (0, "")})


def fake_root(enforce, pattern, pidns=None):
    """Um /sys e um /proc de mentira, so com o que host_facts le (o link do namespace de PID so
    quando `pidns` e dado; sem ele, host_facts presume o inicial)."""
    root = Path(tempfile.mkdtemp(prefix="glintfx-hostfacts-"))
    if enforce is not None:
        (root / "sys/fs/selinux").mkdir(parents=True)
        (root / "sys/fs/selinux/enforce").write_text(enforce)
    (root / "proc/sys/kernel").mkdir(parents=True)
    (root / "proc/sys/kernel/core_pattern").write_text(pattern)
    if pidns is not None:
        (root / "proc/self/ns").mkdir(parents=True)
        os.symlink(pidns, root / "proc/self/ns/pid")
    return root


PIPE = "|/usr/lib/systemd/systemd-coredump %P %u %g %s %t %c %h %d %F\n"


def facts_of(enforce, pattern, run=READABLE, pidns=None):
    root = fake_root(enforce, pattern, pidns)
    try:
        # declarado vazio: a variavel GLINTFX_CGROUP_EXCLUSIVO do espelho nao vaza para o hospedeiro de mentira
        return quiet(lambda: gate.host_facts(root, run, ""))
    finally:
        shutil.rmtree(root)


def fix2_cells():
    """alertas-fix2 (conferencia da fix1): o que a fix1 criou e nenhuma celula guardava."""
    def on():
        return facts(True, True, True, True, True, True)

    return [
        ("29 categoria que so comeca igual (c7,c80) e alheia", safe(
            lambda: gate.avc_class(gate.Avc("x", "s0:c7,c80"), OURS) == "alheio")),
        ("30 escopo como sufixo de outro componente nao e nosso", safe(lambda: not gate.ours_coredump(
            gate.Coredump(APP + "xxx-" + GATE_SCOPE, "", ""), GATE_SCOPE, ""))),
        ("31 journalctl que sai 1: None, nunca lista vazia", safe(
            lambda: quiet(lambda: gate.journal(["x"], FakeRun({"journalctl": (1, "")}))) is None)),
        ("32 journalctl que falta: None, sem traceback", safe(lambda: quiet(lambda: gate.journal(
            ["x"], FakeRun({"journalctl": (FileNotFoundError(2, "journalctl"), "")}))) is None)),
        ("33 journalctl 0 e vazio: ilegivel", safe(
            lambda: gate.has_records(["x"], FakeRun({"journalctl": (0, "")})) is False)),
        ("34 journalctl com um registro: legivel", safe(
            lambda: gate.has_records(["x"], FakeRun({"journalctl": (0, ONE)})) is True)),
        ("35 enforcing e pipe do systemd-coredump", safe(
            lambda: facts_of("1", PIPE) == on())),
        ("36 permissive tambem tem AVC (setroubleshoot avisa)", safe(
            lambda: facts_of("0", PIPE).selinux_enabled is True)),
        ("37 SELinux desligado e core para arquivo: pula", safe(
            lambda: gate.plan(facts_of(None, "core\n"))[0] == "pular")),
        ("38 sem o CLI do docker e sem o systemd-run: fatos ausentes, sem traceback", safe(
            lambda: facts_of("1", PIPE, FakeRun({
                "journalctl": (0, ONE), "docker": (FileNotFoundError(2, "docker"), ""),
                "systemd-run": (FileNotFoundError(2, "systemd-run"), "")})) == facts(
                True, True, False, True, True, False, cli=False))),
        ("39 nenhum registro de auditoria na janela: falta", safe(lambda: quiet(
            lambda: gate.window_gaps(on(), True, [], [{}], READABLE)) == [
            "nenhum registro de auditoria na janela, nem os da partida do conteiner"])),
        ("40 tudo lido na janela e legivel depois: nada falta", safe(lambda: quiet(
            lambda: gate.window_gaps(on(), True, [{}], [{}], READABLE)) == [])),
        ("41 ilegivel DEPOIS da leitura: falta", safe(lambda: quiet(
            lambda: gate.window_gaps(facts(True, False, True, True, True, True), True, [{}], [],
                                     FakeRun({"journalctl": (0, "")}))) == [
            "o diario de auditoria ficou ilegivel depois da leitura"])),
        ("42 nenhum registro do kernel na janela: falta", safe(lambda: quiet(
            lambda: gate.window_gaps(on(), True, [{}], [], READABLE)) == [
            "nenhum registro do kernel na janela, nem os da rede do conteiner"])),
        # D-W8-394 (o advisor, 14/10): sem o CLI do docker nao ha conteiner nosso, e nenhum AVC e
        # atribuivel a nos (ours_avc exige a categoria MCS do conteiner da casa): o AVC nao se aplica.
        ("43 SELinux ligado sem o CLI do docker, sem core dump: pula e diz por que", safe(
            lambda: (lambda d: d[0] == "pular" and any("sem o CLI do docker" in r for r in d[1]))(
                gate.plan(facts(True, False, False, True, True, True, cli=False))))),
        ("44 SELinux ligado sem o CLI do docker, com core dump: mede e declara o limite", safe(
            lambda: (lambda d: d[0] == "medir" and any(r.startswith("LIMITE DECLARADO") for r in d[1]))(
                gate.plan(facts(True, True, False, False, True, True, cli=False))))),
    ]


AUDIT_BPF = {"MESSAGE": "audit: BPF prog-id=4242 op=LOAD", "_TRANSPORT": "audit"}
KERNEL_VETH = {"MESSAGE": "docker0: port 1(veth4242aaa) entered forwarding state",
               "_TRANSPORT": "kernel"}
OUR_AVC = {"MESSAGE": "avc:  denied { write } for pid=42 comm=\"sh\" "
                      "scontext=system_u:system_r:container_t:s0:c7,c8 "
                      "tcontext=system_u:object_r:user_home_t:s0 tclass=dir permissive=0"}
# PRECI-TETO: the ceiling DECIDED for the house container (D-W8-1948), written here by hand
# and never read from the gate under test: 128 processes, 2 GiB, and the swap asked equal.
CEILING_FORMAT = "{{.HostConfig.PidsLimit}} {{.HostConfig.Memory}} {{.HostConfig.MemorySwap}}"
CEILING = "128 2147483648 2147483648"
CEILING_ARGS = ["--pids-limit", "128", "--memory", "2147483648", "--memory-swap", "2147483648"]
SCENE = {"leaf": "", "dump_ts": "", "host_rc": 0, "create_rc": 0, "start_rc": 0, "start_err": "",
         "label": "system_u:system_r:container_t:" + OURS,
         "ceiling": CEILING,
         "extra_mount": "", "raise": {}, "after": {}, "our_dump": False,
         "window": {"_TRANSPORT=audit": [AUDIT_BPF], "_TRANSPORT=kernel": [KERNEL_VETH]}}


# ENTRYPOINT of tests/container/Containerfile: the image runs it, and its argv is the CMD unless
# the create line overrides it with --entrypoint before the image.
COMPOSITOR_ENTRYPOINT = "/usr/local/bin/run_compositor.sh"
COMPOSITOR_USAGE = "usage: run_compositor.sh <socket-name>\n"


def effective_argv(create_argv):
    """The argv docker runs in the container: the entrypoint (--entrypoint before the image, if
    any, else the image's own) plus what comes after the image."""
    image = create_argv.index(gate.HOUSE_IMAGE)
    before = create_argv[:image]
    entry = [before[before.index("--entrypoint") + 1]] if "--entrypoint" in before else [COMPOSITOR_ENTRYPOINT]
    return entry + create_argv[image + 1:]


class FakeHost:
    """O hospedeiro de mentira da MEDICAO inteira (D-W8-427): responde como o systemd-run, o
    docker, o logger, o journalctl e o exec_fixture.sh, pelo cenario; check=True com rc
    diferente de 0 levanta CalledProcessError, como o subprocess.run. Nenhum programa roda."""

    def __init__(self, repo, **scene):
        self.repo, self.scene = str(repo), {**SCENE, **scene}
        self.calls, self.marker, self.unit = [], "", ""
        self.argvs = []
        self.refused = False

    def __call__(self, argv, check=False, **_):
        self.calls.append(argv[0])
        self.argvs.append(list(argv))
        failure = self.scene["raise"].get(argv[0])
        if failure is not None:
            raise failure
        rc, out = self.answer(argv)
        if check and rc != 0:
            raise subprocess.CalledProcessError(rc, argv)
        err = ""
        if argv[:2] == ["docker", "start"]:
            err = COMPOSITOR_USAGE if self.refused else self.scene["start_err"]
        return types.SimpleNamespace(returncode=rc, stdout=out, stderr=err)

    def answer(self, argv):
        if argv[0] == "systemd-run" and "--unit" in argv:
            self.unit = argv[argv.index("--unit") + 1]
            return self.scene["host_rc"], ""
        if argv[0].endswith("exec_fixture.sh"):
            return self.scene["host_rc"], ""
        if argv[0] == "logger":
            self.marker = argv[-1]
        if argv[0] == "docker":
            return self.docker(argv[1:])
        return 0, self.journal(argv) if argv[0] == "journalctl" else ""

    def docker(self, args):
        if args[0] == "create":
            return self.scene["create_rc"], CONTAINER + "\n"
        if args[0] == "start":
            created = [a for a in self.argvs if a[:2] == ["docker", "create"]][-1]
            if effective_argv(created)[0] == COMPOSITOR_ENTRYPOINT:
                self.refused = True  # the image's own ENTRYPOINT: usage, rc 1, nothing runs
                return 1, ""
            return self.scene["start_rc"], ""
        if args[0] == "inspect" and args[2] == CEILING_FORMAT:
            return 0, self.scene["ceiling"] + "\n"
        if args[0] == "inspect" and args[2] == "{{.ProcessLabel}}":
            return 0, self.scene["label"] + "\n"
        if args[0] == "inspect":
            return 0, f"{self.repo} {self.scene['extra_mount']}\n"
        return 0, ""

    def journal(self, argv):
        if "--since" not in argv:  # has_records: [filtro, "-n", "1"], antes e depois da janela
            return ONE if self.scene["after"].get(argv[-3], True) else ""
        wanted = argv[-1]
        if wanted.startswith("SYSLOG_IDENTIFIER="):
            return json.dumps({"MESSAGE": self.marker}) + "\n"
        records = list(self.scene["window"].get(wanted, []))
        if wanted == f"MESSAGE_ID={gate.COREDUMP_MESSAGE_ID}" and self.scene["our_dump"]:
            records.append({"MESSAGE_ID": gate.COREDUMP_MESSAGE_ID, "COREDUMP_CMDLINE": "sh",
                            "COREDUMP_CGROUP": APP + (self.scene["leaf"] or self.unit + ".scope"),
                            "COREDUMP_SIGNAL_NAME": "SIGSEGV",
                            "COREDUMP_TIMESTAMP": self.scene["dump_ts"]})
        return "".join(json.dumps(r) + "\n" for r in records)


@contextmanager
def no_real_process():
    """O tropeco: durante a celula, um subprocess.run de verdade e um erro, nunca um programa."""
    real = subprocess.run

    def tripwire(argv, **_):
        raise RuntimeError(f"processo real chamado fora da costura: {argv}")

    subprocess.run = tripwire
    try:
        yield
    finally:
        subprocess.run = real


def fake_repo():
    repo = Path(tempfile.mkdtemp(prefix="glintfx-hostgate-repo-"))
    (repo / "tests/container").mkdir(parents=True)
    (repo / "tests/container/exec_fixture.sh").write_text("")
    return repo


def measured(**scene):
    """(rc, saida, hospedeiro) de measure() com os fatos presentes e o hospedeiro do cenario."""
    repo, out = fake_repo(), io.StringIO()
    host = FakeHost(repo, **scene)
    try:
        with no_real_process(), redirect_stdout(out):
            rc = gate.measure(repo, "python3", facts(True, True, True, True, True, True),
                              host, lambda _seconds: None)
        return rc, out.getvalue(), host
    finally:
        shutil.rmtree(repo)


def lived(enforce, pattern, pidns=None, **scene):
    """(rc, programas chamados, saida) de live() com raiz e hospedeiro de mentira."""
    repo, root = fake_repo(), fake_root(enforce, pattern, pidns)
    host, out = FakeHost(repo, **scene), io.StringIO()
    try:
        with no_real_process(), redirect_stdout(out):
            rc = gate.live(repo, "python3", host, lambda _seconds: None, root, "")
        return rc, host.calls, out.getvalue()
    finally:
        shutil.rmtree(repo)
        shutil.rmtree(root)


def measure_cells():
    """Redesenho: a ligacao das regras dentro de measure(), que as celulas 1 a 44 nao chamam
    (os sobreviventes MZ1, MZ2 e MZ3 da conferencia da alertas-fix2)."""
    return [
        ("45 janela lida e legivel depois: passa, com o veredito impresso", safe(
            lambda: (lambda r: r[0] == 0 and "montagens: 1, fora do repositorio: []" in r[1]
                     and "avc: lidos=0 nossos=0" in r[1])(measured()))),
        ("46 janela sem registro de auditoria: reprova", safe(lambda: measured(
            window={"_TRANSPORT=kernel": [KERNEL_VETH]})[0] == 1)),
        ("47 diario de auditoria ilegivel depois da leitura: reprova", safe(lambda: measured(
            after={"_TRANSPORT=audit": False})[0] == 1)),
        ("48 rotulo do conteiner sem categoria MCS: reprova", safe(lambda: measured(
            label="system_u:system_r:container_t:s0")[0] == 1)),
        ("49 selftest do hospedeiro saiu 1: reprova", safe(lambda: measured(host_rc=1)[0] == 1)),
        ("50 AVC com a categoria do conteiner da casa: reprova", safe(lambda: measured(
            window={"_TRANSPORT=audit": [AUDIT_BPF, OUR_AVC],
                    "_TRANSPORT=kernel": [KERNEL_VETH]})[0] == 1)),
        ("51 logger ausente: reprova com a razao, sem traceback", safe(
            lambda: (lambda r: r[0] == 1 and "logger indisponivel" in r[1])(measured(**{
                "raise": {"logger": FileNotFoundError(2, "logger")}})))),
        ("52 exec_fixture.sh que nao executa: reprova com a razao, sem traceback", safe(
            lambda: (lambda r: r[0] == 1 and "nao executou" in r[1])(measured(**{
                "raise": {"systemd-run": PermissionError(13, "exec_fixture.sh")}})))),
        ("53 core dump no escopo proprio do portao: reprova", safe(
            lambda: measured(our_dump=True)[0] == 1)),
        ("54 o conteiner montou algo fora do repositorio: reprova", safe(
            lambda: measured(extra_mount="/home/lider")[0] == 1)),
        ("55 o conteiner da casa nao sobe: reprova com a razao, sem traceback", safe(
            lambda: (lambda r: r[0] == 1 and "nao subiu" in r[1])(measured(create_rc=125)))),
        # HOUSE-RC (ALERT-GATE-RC-CALADO, D-W8-1174): um fork recusado sob o teto faz o selftest
        # dentro do conteiner sair com rc diferente de 0, e a causa vai ao stderr do `docker start -a`.
        # Antes, o portao so imprimia o rc e passava (rc 0 na medicao); agora reprova, com a causa.
        ("67 o conteiner da casa sai rc 2 com o fork recusado: reprova, e a causa aparece", safe(
            lambda: (lambda r: r[0] == 1 and "rc=2" in r[1]
                     and "Resource temporarily unavailable" in r[1])(measured(
                         start_rc=2, start_err="fork: Resource temporarily unavailable\n")))),
        # ALERT-GATE-RC-CALADO, cobertura (mutantes m4 a m6): rc negativo (sinal) reprova; o stderr
        # None nao quebra; com rc diferente de 0, o docker rm da casa e chamado.
        ("68 rc -9 (sinal) do conteiner da casa: reprova, com o rc impresso", safe(
            lambda: (lambda r: r[0] == 1 and "rc=-9" in r[1])(measured(start_rc=-9)))),
        ("69 rc 137 do conteiner da casa: reprova, com o rc impresso", safe(
            lambda: (lambda r: r[0] == 1 and "rc=137" in r[1])(measured(start_rc=137)))),
        ("70 stderr None com rc 2: reprova sem AttributeError", safe(
            lambda: (lambda r: r[0] == 1 and "rc=2" in r[1])(measured(start_rc=2, start_err=None)))),
        ("71 stderr None com rc 0: passa sem AttributeError", safe(
            lambda: measured(start_err=None)[0] == 0)),
        ("72 rc 2 da casa: o docker rm -f do conteiner e chamado no caminho de erro", safe(
            lambda: (lambda r: r[0] == 1 and any(a[:3] == ["docker", "rm", "-f"]
                                                 for a in r[2].argvs))(measured(start_rc=2)))),
    ] + ceiling_cells()


def carries(argv, part):
    """True when the list `part` appears in `argv` contiguous, in order."""
    return any(argv[i:i + len(part)] == part for i in range(len(argv)))


def created_with_ceiling(host):
    return any(a[:2] == ["docker", "create"] and carries(a, CEILING_ARGS) for a in host.argvs)


def refused_unstarted(result):
    """A container without the ceiling: rc 1 with the reason, removed, never started."""
    rc, out, host = result
    return (rc == 1 and "nao tem o teto" in out
            and not any(a[:2] == ["docker", "start"] for a in host.argvs)
            and any(a[:3] == ["docker", "rm", "-f"] for a in host.argvs))


def ceiling_cells():
    """PRECI-TETO (D-W8-1948): the house container is created with its own ceiling, and a
    container whose object does not carry it is removed before it starts."""
    return [
        ("63 o docker create da casa leva o teto decidido, e a medicao passa", safe(
            lambda: (lambda r: r[0] == 0 and created_with_ceiling(r[2]))(measured()))),
        ("64 conteiner criado sem teto nenhum: reprova, removido, nunca sobe", safe(
            lambda: refused_unstarted(measured(ceiling="<nil> 0 0")))),
        ("65 conteiner com o teto de processos e sem o de memoria: reprova, nunca sobe", safe(
            lambda: refused_unstarted(measured(ceiling="128 0 0")))),
        # A host without the swap controller reads the swap back as -1: processes and memory
        # hold, so the measurement goes on (the swap is printed, never compared).
        ("66 hospedeiro sem o controle de swap (-1): o teto vale, e a medicao passa", safe(
            lambda: (lambda r: r[0] == 0 and any(a[:2] == ["docker", "start"] for a in r[2].argvs))(
                measured(ceiling="128 2147483648 -1")))),
    ]


def live_cells():
    """Redesenho: live() inteiro, da raiz de mentira ate o veredito."""
    return [
        ("56 live() sem alerta possivel: pulo declarado (77)", safe(
            lambda: lived(None, "core\n")[0] == gate.SKIP)),
        ("57 live() com SELinux e systemd-coredump: mede ate o fim e passa", safe(
            lambda: (lambda r: r[0] == 0 and "logger" in r[1])(lived("1", PIPE)))),
        # alertas-fix3 (M10): sem o CLI do docker nao ha conteiner nem registro do kernel nosso
        # na janela; a falta do kernel so conta com o conteiner rodado (o LIMITE DECLARADO).
        ("62 live() sem o CLI do docker, com core dump: mede, passa e declara o limite", safe(
            lambda: (lambda r: r[0] == 0 and "logger" in r[1]
                     and "host_alert_gate: LIMITE DECLARADO: sem docker" in r[2])(
                lived(None, PIPE, INITIAL,
                      **{"raise": {"docker": FileNotFoundError(2, "docker")}})))),
    ]


INITIAL = "pid:[4026531836]"  # PID_NS_INIT_INO, 0xEFFFFFFC (include/uapi/linux/nsfs.h)
CONTAINER_NS = "pid:[4026534125]"  # o de um conteiner desta maquina, medido em 14/10/2026
ABSENT = {name: FileNotFoundError(2, name) for name in ("journalctl", "systemd-run", "docker",
                                                       "logger")}


def container_cells():
    """D-W8-433 (o CI de 14/10/2026, run 38533813188): num conteiner o core_pattern e o do
    hospedeiro, e o core dump vai a um diario que daqui nao se le: pula e declara o limite."""
    return [
        ("58 core dump fora do namespace de PID inicial, sem AVC: pula e declara o limite", safe(
            lambda: (lambda d: d[0] == "pular" and any("LIMITE DECLARADO" in r for r in d[1]))(
                gate.plan(facts(False, True, False, False, False, False, cli=False,
                                pidns=False))))),
        ("59 host_facts le o namespace de PID: o inicial sim, o do conteiner nao", safe(
            lambda: facts_of("1", PIPE, pidns=INITIAL).initial_pid_namespace is True
            and facts_of("1", PIPE, pidns=CONTAINER_NS).initial_pid_namespace is False)),
        ("60 live() no conteiner do CI (sem journalctl, systemd-run, docker): 77 e o LIMITE", safe(
            lambda: (lambda r: r[0] == gate.SKIP
                     and "host_alert_gate: core dump nao se aplica" in r[2]
                     and "LIMITE DECLARADO: quem mede o core dump" in r[2])(
                lived(None, PIPE, CONTAINER_NS, **{"raise": ABSENT})))),
        ("61 AVC mensuravel e o core dump num conteiner: mede so o AVC", safe(
            lambda: gate.plan(facts(True, True, True, True, False, False, pidns=False))[0]
            == "medir")),
    ]


def cells():
    avcs = gate.avcs_from(gate.read_jsonl(HERE / "audit.jsonl"))
    dumps = gate.coredumps_from(gate.read_jsonl(HERE / "coredump.jsonl"))
    foreign_avcs = [a for a in avcs if a.mcs != OURS]
    our_avcs = [a for a in avcs if a.mcs == OURS]
    foreign_dumps = [d for d in dumps if "brave" in d.cmdline]
    return [
        ("1 le 3 AVCs dos 4 registros de auditoria", len(avcs) == 3),
        ("2 le 3 core dumps dos 4 registros", len(dumps) == 3),
        ("3 categoria do conteiner", gate.mcs_of("system_u:system_r:container_t:s0:c250,c881")
         == "s0:c250,c881"),
        ("4 faixa do usuario nao e categoria", gate.mcs_of(
            "unconfined_u:unconfined_r:unconfined_t:s0-s0:c0.c1023") == ""),
        ("5 sem categoria", gate.mcs_of("system_u:system_r:container_t:s0") == ""),
        ("6 categoria vazia nunca casa", not gate.ours_avc(gate.Avc("x", ""), "")),
        ("7 verde: so AVC de outro projeto", quiet_verdict(foreign_avcs, [], OURS, OWN_SCOPE,
                                                            CONTAINER) == 0),
        # S4: a celula 8 reprova SO pelo AVC nosso. Com a lista inteira, um veredito que culpasse o AVC
        # alheio (o mutante MB1, `!=`) tambem dava 1, e a celula nao distinguia (medido em 13/10/2026).
        ("8 vermelho: so o AVC com a nossa categoria", quiet_verdict(our_avcs, [], OURS, OWN_SCOPE,
                                                                     CONTAINER) == 1),
        ("9 vermelho: core dump do nosso escopo", quiet_verdict([], dumps[:1], OURS, OWN_SCOPE,
                                                                "") == 1),
        ("10 vermelho: core dump do nosso conteiner", quiet_verdict([], dumps[1:2], OURS, "",
                                                                    CONTAINER) == 1),
        ("11 verde: core dump alheio", quiet_verdict([], foreign_dumps, OURS, OWN_SCOPE,
                                                     CONTAINER) == 0),
        ("12 verde: outro conteiner", quiet_verdict([], dumps[1:2], OURS, OWN_SCOPE,
                                                    "abc") == 0),
        ("13 a lista inteira: 1 AVC nosso, 1 alheio e 1 sem categoria; 1 core dump nosso e 2 alheios",
         printed_counts(avcs, dumps, OURS, OWN_SCOPE, "abc") == [
             "avc: lidos=3 nossos=1 alheios=1 nao_atribuiveis=1",
             "coredump: lidos=3 nossos=1 alheios=2"]),
    ] + fix1_cells() + fix2_cells() + measure_cells() + live_cells() + container_cells() + heranca_cells() + host_alert_json_cells() + house_entrypoint_cells()



# --- HERDA (D-A da decisao do CTO, 26/11/2026): o portao herda o escopo da fila ---
# Cada celula escreve o veredito da regra da ordem 2, nunca o le da saida do portao.
PESADO_LEAF = "pesado-00000593-1901020.scope"
PESADO = APP + PESADO_LEAF
TAB_LEAF = "tab(912734).scope"
TAB = APP + TAB_LEAF


def fake_cgroup(root, caminho, pids, mem):
    """Um /proc/self/cgroup e um /sys/fs/cgroup de mentira com o caminho e os tetos dados."""
    (root / "proc/self").mkdir(parents=True, exist_ok=True)
    (root / "proc/self/cgroup").write_text(f"0::{caminho}\n")
    base = root / "sys/fs/cgroup" / caminho.lstrip("/")
    base.mkdir(parents=True, exist_ok=True)
    (base / "pids.max").write_text(f"{pids}\n")
    (base / "memory.max").write_text(f"{mem}\n")
    return root


SEM_SCOPE = FakeRun({"journalctl": (0, ONE), "docker": (0, ""), "systemd-run": (1, "")})


def heranca_facts(caminho, pids="400", mem="8589934592", declarado=None, run=READABLE):
    """Fatos de um hospedeiro com core dump aplicavel (core_pattern do systemd) e o cgroup dado."""
    root = fake_cgroup(Path(tempfile.mkdtemp(prefix="glintfx-heranca-")), caminho, pids, mem)
    (root / "proc/sys/kernel").mkdir(parents=True)
    (root / "proc/sys/kernel/core_pattern").write_text(PIPE)
    try:
        return quiet(lambda: gate.host_facts(root, run, declarado=(
            caminho if declarado is None else declarado)))
    finally:
        shutil.rmtree(root)


def measured_heranca(facts_obj, **scene):
    repo, out = fake_repo(), io.StringIO()
    host = FakeHost(repo, **scene)
    try:
        with no_real_process(), redirect_stdout(out):
            rc = gate.measure(repo, "python3", facts_obj, host, lambda _seconds: None)
        return rc, host, out.getvalue()
    finally:
        shutil.rmtree(repo)


def heranca_facts_obj(folha=PESADO_LEAF):
    return gate.HostFacts(selinux_enabled=False, core_pipe_to_systemd=True, docker_cli=False,
                          docker_image=False, audit_readable=False, system_journal_readable=True,
                          user_scope=False, initial_pid_namespace=True, heranca=folha,
                          heranca_motivo="pids.max=400 memory.max=8589934592")


def heranca_cells():
    """Uma excecao vira celula vermelha com o motivo, nunca derruba a tabela inteira."""
    try:
        return _heranca_cells()
    except Exception as error:  # noqa: BLE001 - a celula reprova e diz por que
        print(f"check_host_alerts_selftest: excecao nas celulas de heranca: {type(error).__name__}: {error}")
        return [("H0 heranca: a medicao nao rodou", False)]


def _heranca_cells():
    antes = str(int((time.time() - 100) * 1e6))  # COREDUMP_TIMESTAMP em microssegundos
    dentro = str(int(time.time() * 1e6))
    # (a) herda: sem systemd-run; o nosso e o da folha herdada (rc 1); o alheio da fila nao conta (rc 0)
    rc_a, host_a, _ = measured_heranca(heranca_facts_obj(), our_dump=True, leaf=PESADO_LEAF, dump_ts=dentro)
    rc_a_alheio, _, _ = measured_heranca(heranca_facts_obj(), our_dump=True,
                                         leaf="pesado-00000071-1168302.scope", dump_ts=dentro)
    # (e) herdado, morte antes da janela: rc 1, e a linha diz que morreu antes da janela
    rc_e, _, out_e = measured_heranca(heranca_facts_obj(), our_dump=True, leaf=PESADO_LEAF, dump_ts=antes)
    cells_out = [
        ("H1 (a) herda: o selftest roda sem systemd-run", "systemd-run" not in host_a.calls),
        ("H2 (a) core dump da folha herdada reprova (rc 1)", rc_a == 1),
        ("H3 (a) core dump de outra pesado-*.scope e alheio (rc 0)", rc_a_alheio == 0),
        ("H4 (e) morte antes da janela continua reprovando e a linha diz 'morto antes da janela'",
         rc_e == 1 and "morto antes da janela" in out_e),
    ]
    # (b) declaracao diferente do caminho lido, sem systemd-run: plan reprova (1)
    f_b = heranca_facts(PESADO, declarado=APP + "outro.scope", run=SEM_SCOPE)
    cells_out.append(("H5 (b) declaracao diferente do cgroup lido: sem heranca, plan reprova",
                      f_b.heranca == "" and gate.plan(f_b)[0] == "reprovar"))
    # (c) folha tab(N).scope com max/max, declaracao igual: nao herda; sem systemd-run, reprova
    f_c = heranca_facts(TAB, pids="max", mem="max", run=SEM_SCOPE)
    cells_out.append(("H6 (c) teto max/max na folha tab(N).scope: nao herda, reprova",
                      f_c.heranca == "" and gate.plan(f_c)[0] == "reprovar"))
    # (d) variavel vazia: heranca nenhuma, e o caminho de hoje (systemd-run) segue valendo
    f_d = heranca_facts(PESADO, declarado="")
    cells_out.append(("H7 (d) variavel vazia: sem heranca, e com systemd-run o plano mede",
                      f_d.heranca == "" and f_d.user_scope and gate.plan(f_d)[0] == "medir"))
    return cells_out


def house_entrypoint_cells():
    """The house container runs its own command, not the image's ENTRYPOINT (run_compositor.sh,
    which takes `sh -c` as a socket name and exits with usage): the create line overrides the
    entrypoint with `--entrypoint sh` right before the image, and the argv after the image is
    `-c ...` alone, so the effective argv is `sh -c ...`."""
    def entrypoint_neutralized(result):
        rc, _, host = result
        created = [a for a in host.argvs if a[:2] == ["docker", "create"]]
        if rc != 0 or len(created) != 1:
            return False
        argv = created[0]
        image = argv.index(gate.HOUSE_IMAGE)
        return (argv[image - 2:image] == ["--entrypoint", "sh"] and argv[image + 1:image + 2] == ["-c"]
                and effective_argv(argv)[:2] == ["sh", "-c"])

    return [
        ("73 conteiner da casa: --entrypoint sh antes da imagem, e o argv efetivo e sh -c ...", safe(
            lambda: entrypoint_neutralized(measured()))),
    ]


def host_alert_json_cells():
    """HOST-ALERT-JSON: a saida do journalctl que nao e JSON reprova (None), sem traceback; e o
    core_pattern ilegivel presume o pipe do systemd-coredump, e a medicao segue exigida."""
    def unreadable_pattern_facts():
        # core_pattern como diretorio: read_text() sai com IsADirectoryError (um OSError), sem
        # depender de permissao de arquivo. Sem SELinux: o medir vem so do pipe presumido, nao do AVC.
        root = fake_root(None, PIPE)
        try:
            pattern = root / "proc/sys/kernel/core_pattern"
            pattern.unlink()
            pattern.mkdir()
            return quiet(lambda: gate.host_facts(root, READABLE, ""))
        finally:
            shutil.rmtree(root)

    return [
        ("J1 journalctl que sai 0 com saida nao-JSON: None, reprova sem traceback", safe(
            lambda: quiet(lambda: gate.journal(["x"], FakeRun({"journalctl": (0, "nao-json")})))
            is None)),
        ("J2 core_pattern ilegivel: presume o pipe e mede (medir), sem traceback", safe(
            lambda: (lambda f: f.core_pipe_to_systemd is True
                     and gate.plan(f)[0] == "medir")(unreadable_pattern_facts()))),
    ]


def main(argv: list[str]) -> int:
    if argv[1:] != ["--selftest"]:
        print("uso: check_host_alerts_selftest.py --selftest")
        return 2
    table = cells()
    failed = [name for name, ok in table if not ok]
    for name in failed:
        print(f"check_host_alerts_selftest: FALHOU a celula {name}")
    print(f"check_host_alerts_selftest: celulas={len(table)} falhas={len(failed)}")
    # The floor is the whole table: a cell dropped from cells() fails here, not only a broken
    # sweep. Raise it with every new cell.
    if len(table) < 82:
        print("check_host_alerts_selftest: menos celulas que o piso (varredura quebrada)")
        return 1
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

