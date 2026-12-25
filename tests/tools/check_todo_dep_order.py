#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_todo_dep_order.py - TODO-DEP-ORDER gate (TODO.md item
# TODO-DEP-ORDER, wave INFRA-CI). Reads the pre-requisite column of the
# "TABELA UNIFICADA" of TODO.md and refuses two things:
#
#   (a) an item whose pre-requisite sits in a LATER wave of the same family;
#   (b) a dependency cycle, a self-loop included.
#
# Legacy violations of (a) live in tests/todo_dep_order_legacy.txt. That
# list only shrinks: a new violation that is not listed reproves, and a
# listed pair that stopped being a violation reproves as dead. Cycles
# never have a legacy entry.
#
# The gate only READS TODO.md. It never writes it.
#
# Reading rules, all declared here so nothing is silent:
#   - the table is found by the "## TABELA UNIFICADA" heading and its header
#     row; the columns ID, Onda and Pre-requisito are resolved BY NAME from
#     that header, never by a fixed position;
#   - a row with a raw "|" inside a description has more cells than the
#     header: ID and Onda are read from the left, the pre-requisite from
#     the right (header size minus the pre-requisite index), and the row is
#     counted as "lida pela direita";
#   - a dependency is any token of the table's OWN ID set that appears in
#     the pre-requisite cell, prose included (closed enumeration, GL-40
#     item 5). A word that is not a table ID is not a dependency;
#   - wave families: product waves W<n>[a-z][-X] (X one uppercase letter),
#     ordered by n, then by the lowercase letter, then by the suffix, so
#     W5 < W5-P < W6 < W6a < W6b < W9 < W9-B < W9-K < W10; maintenance waves
#     WM<n>, ordered by n. Every other label (INFRA-CI, TROCA-*, W-PNG-*,
#     W-ERRCOPY, the accented POS-1.0 label, a prose wave) has NO declared
#     order: an edge that touches it is counted, never judged.
#
# NOT checked, and printed in every report: same-wave pairs (counted only;
# the TODO's CHK-07 rule calls them a defect, this gate does not enforce
# it), order between different families, pre-requisite cells with no
# recognizable ID (counted and listed), rows with a broken column count
# (counted and listed), and the status or description of each item.
#
# Piso (GL-40): no table, a header without the three columns, zero rows,
# or zero comparable edges reproves. The counts print on every run.
#
# Usage:
#   check_todo_dep_order.py [REPO_ROOT]     gate over REPO_ROOT/TODO.md
#   check_todo_dep_order.py --selftest      controls, positive and negative

import os
import re
import sys

TODO_NAME = "TODO.md"
LEGACY_RELPATH = os.path.join("tests", "todo_dep_order_legacy.txt")
TABLE_HEADING = "## TABELA UNIFICADA"
HEADER_START = "| WSJF |"
REQUIRED_COLUMNS = ("ID", "Onda", "Pr\u00e9-requisito")
ID_TOKEN = re.compile(r"[A-Za-z][A-Za-z0-9]*(?:-[A-Za-z0-9.]+)*")
ID_SHAPED = re.compile(r"^[A-Z][A-Za-z0-9]*(?:-[A-Za-z0-9.]+)*$")
PRODUCT_WAVE = re.compile(r"^W(\d+)([a-z])?(?:-([A-Z]))?$")
MAINT_WAVE = re.compile(r"^WM(\d+)$")
DASH_PREFIXES = ("\u2014", "-", "Nenhum")
MOTIVE_MIN_WORDS = 5
MOTIVE_BANNED = {
    "legado", "antigo", "historico", "hist\u00f3rico", "n/a", "na", "todo",
    "idem", "ver acima", "mesmo motivo", "sem motivo",
}


def _safe(text):
    # Table text carries accents and symbols; the report must print on every
    # console (cp1252 on Windows), so anything from the table goes ASCII-safe.
    return str(text).encode("ascii", "backslashreplace").decode("ascii")


def _cells(line):
    return [cell.strip() for cell in line.strip()[1:-1].split("|")]


def wave_key(label):
    """Sort key inside a family, or None when the label has no declared order."""
    match = PRODUCT_WAVE.match(label)
    if match:
        return ("W", int(match.group(1)), match.group(2) or "", match.group(3) or "")
    match = MAINT_WAVE.match(label)
    if match:
        return ("WM", int(match.group(1)), "", "")
    return None


def comparable(key_a, key_b):
    return key_a is not None and key_b is not None and key_a[0] == key_b[0]


def later_than(key_pre, key_item):
    # Both keys belong to the same family (checked by comparable()); the
    # tuple after the family tag orders by number, letter, then suffix.
    return key_pre[1:] > key_item[1:]


def is_dash_cell(pre):
    text = pre.strip()
    return text.startswith(DASH_PREFIXES)


def parse_table(text, header_columns=REQUIRED_COLUMNS):
    """Return (rows, info, errors). Each row: line, id, onda, pre."""
    lines = text.splitlines()
    info = {"linhas_tabela": 0, "lidas_pela_direita": 0, "linhas_curtas": []}
    start = None
    for number, line in enumerate(lines):
        if line.strip() == TABLE_HEADING:
            start = number
            break
    if start is None:
        return [], info, ["cabecalho '## TABELA UNIFICADA' nao encontrado"]
    head = None
    for number in range(start + 1, len(lines)):
        if lines[number].startswith(HEADER_START):
            head = number
            break
    if head is None:
        return [], info, ["linha de cabecalho '| WSJF |' nao encontrada sob a tabela"]
    header = _cells(lines[head])
    errors = ["coluna '%s' ausente no cabecalho" % col
              for col in header_columns if col not in header]
    if errors:
        return [], info, errors
    id_index = header.index("ID")
    onda_index = header.index("Onda")
    pre_index = header.index("Pr\u00e9-requisito")
    from_right = len(header) - pre_index
    rows = []
    for number in range(head + 2, len(lines)):
        line = lines[number]
        if not line.startswith("|"):
            break
        info["linhas_tabela"] += 1
        cells = _cells(line)
        if len(cells) < len(header):
            info["linhas_curtas"].append((number + 1, cells[id_index] if len(cells) > id_index else "?"))
            continue
        if len(cells) != len(header):
            info["lidas_pela_direita"] += 1
        rows.append({
            "line": number + 1,
            "id": cells[id_index],
            "onda": cells[onda_index],
            "pre": cells[len(cells) - from_right],
        })
    return rows, info, []


def find_cycles(graph):
    """Back edges of an iterative DFS; each cycle is a node list closing on itself."""
    cycles = []
    color = {}
    for root in sorted(graph):
        if color.get(root):
            continue
        color[root] = 1
        path = [root]
        stack = [(root, iter(sorted(graph.get(root, ()))))]
        while stack:
            node, neighbours = stack[-1]
            nxt = next(neighbours, None)
            if nxt is None:
                stack.pop()
                path.pop()
                color[node] = 2
                continue
            state = color.get(nxt, 0)
            if state == 0:
                color[nxt] = 1
                path.append(nxt)
                stack.append((nxt, iter(sorted(graph.get(nxt, ())))))
            elif state == 1:
                cycles.append(path[path.index(nxt):] + [nxt])
    return cycles


def analyze(todo_text, header_columns=REQUIRED_COLUMNS):
    rows, info, errors = parse_table(todo_text, header_columns)
    report = {"errors": errors, "info": info, "rows": len(rows), "violations": [],
              "cycles": [], "duplicates": [], "same_wave": [], "non_comparable": 0,
              "comparable": 0, "earlier": 0, "edges": 0, "no_id": [], "outside": {},
              "labels_outside": {}}
    if errors:
        return report
    by_id = {}
    for row in rows:
        if row["id"] in by_id:
            report["duplicates"].append(row["id"])
        by_id[row["id"]] = row
    graph = {}
    edges = set()
    for row in rows:
        tokens = [token.rstrip(".") for token in ID_TOKEN.findall(row["pre"])]
        found = [token for token in tokens if token in by_id]
        if not found and not is_dash_cell(row["pre"]):
            report["no_id"].append((row["id"], row["pre"][:60]))
        for token in tokens:
            if token not in by_id and ID_SHAPED.match(token) and (
                    "-" in token or any(ch.isdigit() for ch in token)):
                report["outside"][token] = report["outside"].get(token, 0) + 1
        for token in found:
            edges.add((row["id"], token))
            graph.setdefault(row["id"], set()).add(token)
    report["edges"] = len(edges)
    for item, pre in sorted(edges):
        if item == pre:
            continue
        key_item = wave_key(by_id[item]["onda"])
        key_pre = wave_key(by_id[pre]["onda"])
        if not comparable(key_item, key_pre):
            report["non_comparable"] += 1
            continue
        report["comparable"] += 1
        if later_than(key_pre, key_item):
            report["violations"].append((item, pre))
        elif key_pre == key_item:
            report["same_wave"].append((item, pre))
        else:
            report["earlier"] += 1
    for row in rows:
        if wave_key(row["onda"]) is None:
            label = row["onda"]
            report["labels_outside"][label] = report["labels_outside"].get(label, 0) + 1
    report["cycles"] = find_cycles(graph)
    report["by_id"] = by_id
    return report


def parse_legacy(text):
    """Return (pairs, errors): pairs maps (item, prereq) to the legacy line number."""
    pairs = {}
    errors = []
    for number, raw in enumerate(text.splitlines(), start=1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = [part.strip() for part in line.split("|", 2)]
        if len(parts) != 3 or not parts[0] or not parts[1]:
            errors.append("legado linha %d: formato e ITEM|PREREQUISITO|motivo" % number)
            continue
        motive = parts[2]
        if len(motive.split()) < MOTIVE_MIN_WORDS or motive.lower() in MOTIVE_BANNED:
            errors.append("legado linha %d: motivo com menos de %d palavras reais"
                          % (number, MOTIVE_MIN_WORDS))
            continue
        key = (parts[0], parts[1])
        if key in pairs:
            errors.append("legado linha %d: par %s<-%s repetido" % (number, _safe(key[0]), _safe(key[1])))
            continue
        pairs[key] = number
    return pairs, errors


def run_gate(todo_text, legacy_text, header_columns=REQUIRED_COLUMNS):
    """Return (rc, report_lines). rc 0 passes, 1 reproves."""
    out = []
    fails = []
    report = analyze(todo_text, header_columns)
    out.append("check_todo_dep_order: escopo: pre-requisito de cada linha da TABELA UNIFICADA "
               "de TODO.md, lido pelo cabecalho (colunas ID, Onda, Pr\u00e9-requisito).")
    out.append("  NAO varre: ordem entre familias diferentes; ondas sem ordem declarada; "
               "pre-requisito sem ID reconhecivel; mesma onda (so contada, nao reprova); "
               "status e descricao.")
    if report["errors"]:
        fails.extend(report["errors"])
    if legacy_text is None:
        fails.append("arquivo de legado ausente: %s" % LEGACY_RELPATH)
        legacy_text = ""
    legacy, legacy_errors = parse_legacy(legacy_text)
    fails.extend(legacy_errors)
    if not report["errors"]:
        info = report["info"]
        out.append("  linhas de tabela: %d; lidas pela direita (| cru na descricao): %d; "
                   "curtas, nao lidas: %d"
                   % (info["linhas_tabela"], info["lidas_pela_direita"], len(info["linhas_curtas"])))
        out.append("  itens lidos: %d; arestas (pre-requisito por ID da tabela): %d; "
                   "comparaveis: %d (anteriores %d, mesma onda %d, posteriores %d); "
                   "sem ordem declarada: %d"
                   % (report["rows"], report["edges"], report["comparable"], report["earlier"],
                      len(report["same_wave"]), len(report["violations"]), report["non_comparable"]))
        out.append("  ciclos: %d; IDs duplicados: %d; pre-requisito sem ID: %d; "
                   "IDs fora da tabela: %d; legado: %d entrada(s)"
                   % (len(report["cycles"]), len(report["duplicates"]), len(report["no_id"]),
                      len(report["outside"]), len(legacy)))
        if report["rows"] == 0:
            fails.append("piso: zero linhas lidas da tabela")
        if report["comparable"] == 0 and report["rows"] > 0:
            fails.append("piso: zero arestas comparaveis; a leitura das ondas nao olhou nada")
        if report["duplicates"]:
            fails.append("ID duplicado na tabela: %s" % ", ".join(_safe(x) for x in report["duplicates"]))
        for cycle in report["cycles"]:
            fails.append("ciclo de dependencia: %s" % " -> ".join(_safe(x) for x in cycle))
        viol = set(report["violations"])
        for item, pre in report["violations"]:
            if (item, pre) not in legacy:
                ki = report["by_id"][item]["onda"]
                kp = report["by_id"][pre]["onda"]
                fails.append("ordem: %s (onda %s) depende de %s (onda %s), posterior; "
                             "nao esta no legado" % (_safe(item), _safe(ki), _safe(pre), _safe(kp)))
        for item, pre in sorted(set(legacy) - viol):
            fails.append("legado morto: %s<-%s deixou de ser violacao; apague a linha do legado"
                         % (_safe(item), _safe(pre)))
        for item, pre in report["no_id"][:20]:
            out.append("  nao conferido: %s (pre-requisito sem ID: %s)" % (_safe(item), _safe(pre)))
        if report["labels_outside"]:
            summary = ", ".join("%s x%d" % (_safe(k), v) for k, v in sorted(report["labels_outside"].items()))
            out.append("  ondas sem ordem declarada (contadas, nao julgadas): %s" % summary)
        for line_no, cell in info["linhas_curtas"][:20]:
            out.append("  linha %d curta, nao lida: %s" % (line_no, _safe(cell)))
    if fails:
        for message in fails:
            out.append("FALHOU: " + message)
        out.append("check_todo_dep_order: FALHOU (%d problema(s))" % len(fails))
        return 1, out
    out.append("check_todo_dep_order: ok (%d posterior(es), todas no legado; %d ciclo(s))"
               % (len(report["violations"]), len(report["cycles"])))
    return 0, out


# --- fixtures e controles do --selftest -----------------------------------

_HEADER = ("| WSJF | ID | Onda | Grupo | Descri\u00e7\u00e3o T\u00e9cnica | Prioridade | Pr\u00e9-requisito "
           "| Dificuldade | Status | Estado Auditado |")
_SEPARATOR = "| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |"


def _table(rows, raw_rows=(), header=_HEADER):
    lines = ["# fixture", "", TABLE_HEADING, "", header, _SEPARATOR]
    for item, wave, pre in rows:
        lines.append("| 1.00 | %s | %s | Funda\u00e7\u00e3o | desc | M\u00e9dia | %s | M\u00e9dia | Pendente | \u2014 |"
                     % (item, wave, pre))
    lines.extend(raw_rows)
    lines.append("")
    return "\n".join(lines)


_MOTIVE = "motivo de teste com cinco palavras reais"


def _legacy(*pairs):
    return "\n".join("%s|%s|%s" % (a, b, _MOTIVE) for a, b in pairs) + ("\n" if pairs else "")


def _controls():
    """(name, todo_text, legacy_text, expected_rc, must_contain, must_not_contain)."""
    controls = []
    controls.append(("positivo: ordem respeitada passa",
                     _table([("A", "W1", "\u2014"), ("B", "W2", "A"),
                             ("C", "W2", "A, (todas as fatias da onda)")]),
                     "", 0, "ok (0 posterior", None))
    controls.append(("posterior fora do legado reprova",
                     _table([("A", "W1", "B"), ("B", "W3", "\u2014")]),
                     "", 1, "nao esta no legado", None))
    controls.append(("posterior listada no legado passa",
                     _table([("A", "W1", "B"), ("B", "W3", "\u2014")]),
                     _legacy(("A", "B")), 0, "ok (1 posterior", None))
    controls.append(("entrada do legado que deixou de violar reprova como morta",
                     _table([("A", "W1", "\u2014"), ("B", "W3", "\u2014")]),
                     _legacy(("A", "B")), 1, "legado morto: A<-B", None))
    controls.append(("ciclo de dois itens reprova",
                     _table([("A", "W1", "B"), ("B", "W1", "A")]),
                     "", 1, "ciclo de dependencia", None))
    controls.append(("ciclo reprova mesmo se listado no legado",
                     _table([("A", "W1", "B"), ("B", "W1", "A")]),
                     _legacy(("A", "B"), ("B", "A")), 1, "ciclo de dependencia", None))
    controls.append(("auto-dependencia reprova como ciclo",
                     _table([("S", "W1", "S"), ("T", "W1", "\u2014")]),
                     "", 1, "ciclo de dependencia: S -> S", None))
    controls.append(("tabela sem linha reprova (piso)",
                     _table([]), "", 1, "piso: zero linhas lidas", None))
    controls.append(("cabecalho sem a coluna Pr\u00e9-requisito reprova",
                     _table([("A", "W1", "\u2014")],
                            header="| WSJF | ID | Onda | Grupo | Descri\u00e7\u00e3o T\u00e9cnica | Prioridade | Dificuldade | Status | Estado Auditado | x |"),
                     "", 1, "coluna 'Pr\u00e9-requisito' ausente", None))
    controls.append(("sem o cabecalho da tabela reprova",
                     "# sem tabela\n", "", 1, "cabecalho '## TABELA UNIFICADA' nao encontrado", None))
    controls.append(("zero arestas comparaveis reprova (piso)",
                     _table([("A", "INFRA-CI", "\u2014"), ("B", "W2", "A")]),
                     "", 1, "piso: zero arestas comparaveis", None))
    controls.append(("linha com | cru na descricao e lida pela direita",
                     _table([("D", "W3", "\u2014")],
                            raw_rows=["| 1.00 | C | W1 | Funda\u00e7\u00e3o | desc a | b | M\u00e9dia | D | M\u00e9dia | Pendente | \u2014 |"]),
                     "", 1, "C (onda W1) depende de D (onda W3)", None))
    controls.append(("ordem de sub-onda: W6a depende de W6b reprova, W6b de W6a passa",
                     _table([("A", "W6a", "B"), ("B", "W6b", "\u2014"),
                             ("C", "W6b", "D"), ("D", "W6a", "\u2014")]),
                     "", 1, "A (onda W6a) depende de B (onda W6b)", "C (onda W6b)"))
    controls.append(("W5 com sufixo: W5 depende de W5-P e posterior",
                     _table([("E", "W5", "F"), ("F", "W5-P", "\u2014")]),
                     "", 1, "E (onda W5) depende de F (onda W5-P)", None))
    controls.append(("mesma onda e contada, nao reprova",
                     _table([("A", "W2", "B"), ("B", "W2", "\u2014")]),
                     "", 0, "mesma onda", None))
    controls.append(("familia WM compara por numero e reprova posterior",
                     _table([("A", "WM1", "B"), ("B", "WM3", "\u2014"), ("C", "WM2", "W1"), ("W1", "W1", "\u2014")]),
                     "", 1, "A (onda WM1) depende de B (onda WM3)", "C (onda WM2)"))
    controls.append(("ID duplicado reprova",
                     _table([("A", "W1", "\u2014"), ("A", "W2", "\u2014")]),
                     "", 1, "ID duplicado na tabela: A", None))
    controls.append(("legado com motivo vazio reprova",
                     _table([("A", "W1", "B"), ("B", "W3", "\u2014")]),
                     "A|B|legado", 1, "motivo com menos de 5 palavras reais", None))
    controls.append(("legado sem os tres campos reprova",
                     _table([("A", "W1", "B"), ("B", "W3", "\u2014")]),
                     "A|B\n", 1, "formato e ITEM|PREREQUISITO|motivo", None))
    controls.append(("legado com par repetido reprova",
                     _table([("A", "W1", "B"), ("B", "W3", "\u2014")]),
                     _legacy(("A", "B"), ("A", "B")), 1, "par A<-B repetido", None))
    return controls


def selftest():
    _selftest_entry_guard_control()
    failures = []
    controls = _controls()
    for name, todo, legacy, expected_rc, must, must_not in controls:
        rc, lines = run_gate(todo, legacy)
        text = "\n".join(lines)
        ok = rc == expected_rc and (must is None or must in text) and (
            must_not is None or must_not not in text)
        if ok:
            print("selftest: %s - ok" % name)
        else:
            failures.append(name)
            print("selftest: %s - FALHOU (rc %d, esperado %d, procurado %r)"
                  % (name, rc, expected_rc, must), file=sys.stderr)
            print(text, file=sys.stderr)
    if failures:
        print("check_todo_dep_order.py --selftest: FALHOU (%d de %d controles)"
              % (len(failures), len(controls)), file=sys.stderr)
        return 1
    print("check_todo_dep_order.py --selftest: os %d controles OK" % len(controls))
    return 0


def main(argv):
    if argv and argv[0] == "--selftest":
        return selftest()
    root = argv[0] if argv else os.getcwd()
    todo_path = os.path.join(root, TODO_NAME)
    legacy_path = os.path.join(root, LEGACY_RELPATH)
    try:
        with open(todo_path, "r", encoding="utf-8") as handle:
            todo_text = handle.read()
    except OSError as exc:
        print("check_todo_dep_order: FALHOU, nao consegui ler %s: %s" % (todo_path, exc), file=sys.stderr)
        return 1
    legacy_text = None
    if os.path.isfile(legacy_path):
        with open(legacy_path, "r", encoding="utf-8") as handle:
            legacy_text = handle.read()
    rc, lines = run_gate(todo_text, legacy_text)
    for line in lines:
        print(line, file=sys.stderr if rc else sys.stdout)
    return rc


# Set to True only by _selftest_entry_guard_control(), once its cases pass, as the first
# statement of the selftest entry. _check_selftest_ran() reads it after main() returns.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        exit_code = main(sys.argv[1:])
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
    sys.exit(exit_code)
'''

_GUARD_MESSAGE = ("check_todo_dep_order.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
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
        ("não rodou", ["check_todo_dep_order.py", "--selftest"], False, 1, _GUARD_MESSAGE + "\n"),
        ("rodou", ["check_todo_dep_order.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_todo_dep_order.py"], False, None, ""),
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
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        exit_code = main(sys.argv[1:])
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
    sys.exit(exit_code)
