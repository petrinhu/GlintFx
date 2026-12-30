#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# trava_agente_bigtech.py - project hook that enforces GL-51: only agents of the bigtech plugin
# (subagent_type starting with "bigtech:") may be opened in this project.
# Hook entry point: `pre` (PreToolUse on Agent and Task). `--selftest` runs the controls in-process
# (no subprocess, no recursion into this script). Standard library only (GL-07).
#
# Exit codes: 0 allows; 2 blocks, with the reason on stderr in pt-br, which Claude Code shows to the model.
# Fail closed: input that cannot be read or parsed is blocked. Any other tool is never touched.
#
# Not caught by this hook: agents started by Workflow scripts, by skills that run in their own process,
# or by a separate Claude Code session. Only the Agent and Task tool calls of the session whose
# .claude/settings.local.json registers this hook are seen.

import json
import sys

PREFIX = "bigtech:"
GUARDED_TOOLS = ("Agent", "Task")

MSG_HEAD = (
    "Trava GL-51 (bigtech): agente bloqueado neste projeto. "
    "Motivo: {motivo}. "
    "Use um agente do plugin bigtech, com subagent_type comecando por 'bigtech:' "
    "(ex.: subagent_type \"bigtech:<nome-do-agente>\"); para montar a equipe, use /bigtech:bigtech. "
    "Agente generico (general-purpose, sem tipo ou 'fork') nao e permitido aqui."
)


def deny(motivo):
    return 2, MSG_HEAD.format(motivo=motivo)


def decide_text(text):
    """Return (exit_code, message). Message is empty when allowed."""
    try:
        event = json.loads(text)
    except (ValueError, TypeError):
        return deny("entrada do hook ilegivel (fail closed)")
    if not isinstance(event, dict):
        return deny("entrada do hook fora do formato esperado (fail closed)")
    if event.get("tool_name") not in GUARDED_TOOLS:
        return 0, ""
    tool_input = event.get("tool_input")
    if not isinstance(tool_input, dict):
        return deny("tool_input ilegivel (fail closed)")
    kind = tool_input.get("subagent_type")
    if kind is None or kind == "":
        return deny("subagent_type ausente, que cai no agente generico")
    if not isinstance(kind, str):
        return deny("subagent_type fora do formato de texto")
    if kind == "fork":
        return deny("subagent_type 'fork' nao e agente bigtech")
    if kind.startswith(PREFIX) and len(kind) > len(PREFIX):
        return 0, ""
    return deny("subagent_type '" + kind + "' nao comeca por 'bigtech:'")


def selftest():
    def case(event, want_code, label):
        text = event if isinstance(event, str) else json.dumps(event)
        code, _ = decide_text(text)
        return None if code == want_code else label

    def call(kind, name="Agent"):
        return {"tool_name": name, "tool_input": {"subagent_type": kind, "prompt": "x"}}

    controls = [
        (call("bigtech:backend-engineer"), 0, "bigtech permitido"),
        (call("bigtech:devops-sre", "Task"), 0, "bigtech via Task permitido"),
        (call("general-purpose"), 2, "general-purpose negado"),
        (call("general-purpose", "Task"), 2, "general-purpose via Task negado"),
        (call("fork"), 2, "fork negado"),
        ({"tool_name": "Agent", "tool_input": {"prompt": "x"}}, 2, "tipo omitido negado"),
        (call(""), 2, "tipo vazio negado"),
        (call(None), 2, "tipo nulo negado"),
        (call(123), 2, "tipo nao textual negado"),
        (call("bigtech:"), 2, "prefixo sem nome negado"),
        (call("Bigtech:backend-engineer"), 2, "prefixo com maiuscula negado"),
        (call("bigtech-backend"), 2, "sem dois-pontos negado"),
        ({"tool_name": "Agent", "tool_input": "x"}, 2, "tool_input nao objeto negado"),
        ({"tool_name": "Bash", "tool_input": {"command": "ls"}}, 0, "outra ferramenta livre"),
        ({"tool_name": "WebSearch", "tool_input": {"query": "x"}}, 0, "busca livre"),
        ("nao e json {", 2, "JSON invalido negado"),
        ("[1, 2]", 2, "lista no lugar de objeto negada"),
    ]
    falhas = [label for event, want, label in
              ((e, w, l) for e, w, l in controls) if case(event, want, label)]
    if falhas:
        sys.stderr.write("selftest FALHOU: " + "; ".join(falhas) + "\n")
        return 1
    sys.stdout.write("selftest OK: %d controles\n" % len(controls))
    return 0


def main(argv):
    if argv and argv[0] == "--selftest":
        return selftest()
    if argv and argv[0] != "pre":
        sys.stderr.write("uso: trava_agente_bigtech.py pre|--selftest\n")
        return 1
    try:
        text = sys.stdin.read()
    except (OSError, ValueError):
        text = None
    if text is None:
        code, msg = deny("entrada do hook ilegivel (fail closed)")
    else:
        code, msg = decide_text(text)
    if msg:
        sys.stderr.write(msg + "\n")
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
