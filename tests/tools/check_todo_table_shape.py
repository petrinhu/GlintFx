#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_todo_table_shape.py - TODO-TABLE-SHAPE gate (TODO.md item
# TABELA-DE-PENDENCIAS-NAO-TEM-PORTAO-DE-FORMA, wave WM13). The TODO.md
# table is read by people and by other gates through its columns. A raw
# "|" inside one cell adds a column and shifts every later cell (the
# Status moved silently on 22/09/2026 and again on 20/12/2026). This gate
# refuses that shape before it reaches the table.
#
# Rules, all declared here so nothing is silent:
#   - the table is the one that follows the "## TABELA UNIFICADA" heading;
#   - a cell separator is an UNESCAPED pipe: a backslash before the pipe
#     ("\|", the repository's form inside code spans) does not separate;
#   - every row of the table, the header and the separator row included,
#     has exactly EXPECTED_COLUMNS cells, and every row starts and ends
#     with an unescaped pipe;
#   - the table is one block: no blank line inside it, no second table,
#     and nothing but blank lines after its last row (EOF right after it);
#   - the header has EXPECTED_COLUMNS cells (it names the columns, the
#     gate does not check their names: check_todo_dep_order.py does).
#
# NOT checked: the content of a cell, the Status values, the order of the
# rows, or the dependencies (other gates own those).
#
# Piso (GL-40): fewer than PISO_LINHAS_DADOS data rows reproves. A table
# that shrinks below the floor is a parse that stopped early, not a table
# that got shorter. The counts print on every run.
#
# The gate only READS TODO.md. It never writes it. Pure python: it runs the
# same on every platform.
#
# Usage:
#   check_todo_table_shape.py [REPO_ROOT]   gate over REPO_ROOT/TODO.md
#   check_todo_table_shape.py --selftest    controls, positive and negative

import os
import re
import sys

TODO_NAME = "TODO.md"
TABLE_HEADING = "## TABELA UNIFICADA"
EXPECTED_COLUMNS = 10
PISO_LINHAS_DADOS = 500
UNESCAPED_PIPE = re.compile(r"(?<!\\)\|")
SEPARATOR_CELL = re.compile(r"^:?-+:?$")


def _safe(text):
    # Table text carries accents; the report must print on every console.
    return str(text).encode("ascii", "backslashreplace").decode("ascii")


def _cells(line):
    """Cells of one table row, split on unescaped pipes only."""
    parts = UNESCAPED_PIPE.split(line.strip())
    # A well-formed row starts and ends with a separator: the two empty
    # edge pieces are not cells.
    return parts[1:-1]


def _row_defect(line):
    """Return a message when the row does not start and end with a bare pipe."""
    text = line.strip()
    if not text.startswith("|"):
        return "linha nao comeca com barra"
    if not text.endswith("|") or text.endswith("\\|"):
        return "linha nao termina em barra nao escapada"
    return None


def check_shape(todo_text):
    """Return (errors, info). info holds the counts printed on every run."""
    errors = []
    info = {"linhas_tabela": 0, "linhas_dados": 0, "escapadas": 0}
    lines = todo_text.split("\n")
    headings = [i for i, line in enumerate(lines) if line.rstrip() == TABLE_HEADING]
    if len(headings) != 1:
        errors.append("cabecalho '%s' nao encontrado ou repetido (%d ocorrencias)"
                      % (TABLE_HEADING, len(headings)))
        return errors, info
    head = headings[0]
    start = None
    for i in range(head + 1, len(lines)):
        if lines[i].startswith("|"):
            start = i
            break
        if lines[i].strip():
            errors.append("linha %d: texto entre o cabecalho e a tabela" % (i + 1))
            return errors, info
    if start is None:
        errors.append("nenhuma linha de tabela depois do cabecalho '%s'" % TABLE_HEADING)
        return errors, info
    for i in range(0, head):
        if lines[i].startswith("|"):
            errors.append("linha %d: linha de tabela antes do cabecalho" % (i + 1))
    end = start
    while end < len(lines) and lines[end].startswith("|"):
        end += 1
    block = list(range(start, end))
    info["linhas_tabela"] = len(block)
    info["linhas_dados"] = max(0, len(block) - 2)
    for i in range(end, len(lines)):
        if lines[i].strip():
            if lines[i].startswith("|"):
                errors.append("linha %d: linha em branco dentro da tabela ou segunda tabela "
                              "depois de linha em branco" % (i + 1))
            else:
                errors.append("linha %d: conteudo depois da ultima linha da tabela "
                              "(EOF deve vir logo apos a ultima linha)" % (i + 1))
            break
    for number, i in enumerate(block):
        line = lines[i]
        defect = _row_defect(line)
        if defect:
            errors.append("linha %d: %s" % (i + 1, defect))
            continue
        cells = _cells(line)
        if number == 0:
            if len(cells) != EXPECTED_COLUMNS:
                errors.append("cabecalho: %d colunas, esperado %d"
                              % (len(cells), EXPECTED_COLUMNS))
            continue
        if number == 1:
            if len(cells) != EXPECTED_COLUMNS or not all(
                    SEPARATOR_CELL.match(cell.strip()) for cell in cells):
                errors.append("linha %d: separador do cabecalho invalido (%d colunas)"
                              % (i + 1, len(cells)))
            continue
        info["escapadas"] += line.count("\\|")
        if len(cells) != EXPECTED_COLUMNS:
            errors.append("linha %d: %d colunas, esperado %d (barra crua `|` dentro de "
                          "uma celula ou coluna faltando)"
                          % (i + 1, len(cells), EXPECTED_COLUMNS))
    if info["linhas_dados"] < PISO_LINHAS_DADOS:
        errors.append("piso: %d linhas de dados, minimo %d; a leitura parou antes do fim"
                      % (info["linhas_dados"], PISO_LINHAS_DADOS))
    return errors, info


def run_gate(todo_text):
    """Return (rc, report_lines). rc 0 passes, 1 reproves."""
    errors, info = check_shape(todo_text)
    out = [
        "check_todo_table_shape: escopo: cada linha da TABELA UNIFICADA de TODO.md, "
        "separada por barra NAO escapada, tem exatamente %d colunas; uma tabela so; "
        "sem linha em branco; EOF logo apos a ultima linha." % EXPECTED_COLUMNS,
        "  NAO varre: conteudo das celulas, Status, ordem das linhas, dependencias.",
        "  linhas de tabela: %d; linhas de dados: %d (piso %d); barras escapadas "
        "(\\|) em linhas de dados: %d"
        % (info["linhas_tabela"], info["linhas_dados"], PISO_LINHAS_DADOS, info["escapadas"]),
    ]
    for error in errors[:30]:
        out.append("  FALHA: %s" % _safe(error))
    if len(errors) > 30:
        out.append("  ... e mais %d falha(s)" % (len(errors) - 30))
    if errors:
        out.append("check_todo_table_shape: REPROVADO (%d falha(s))" % len(errors))
        return 1, out
    out.append("check_todo_table_shape: ok (%d linhas de dados em %d colunas)"
               % (info["linhas_dados"], EXPECTED_COLUMNS))
    return 0, out


# --- fixtures e controles do --selftest -----------------------------------

_HEADER = ("| WSJF | ID | Onda | Grupo | Descricao Tecnica | Prioridade | Pre-requisito "
           "| Dificuldade | Status | Estado Auditado |")
_SEPARATOR = "| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |"


def _row(index):
    return ("| 1.00 | ITEM-%d | W1 | Fundacao | descricao | Media | - | Media | Pendente | - |"
            % index)


def _table(rows=PISO_LINHAS_DADOS, header=_HEADER, edit=None):
    """Fixture: a table of `rows` valid rows. edit(lines) may change the lines."""
    lines = ["# fixture", "", TABLE_HEADING, "", header, _SEPARATOR]
    lines.extend(_row(i) for i in range(rows))
    lines.append("")
    if edit is not None:
        edit(lines)
    return "\n".join(lines)


def _replace_row(index, old, new):
    def edit(lines):
        position = 6 + index
        assert old in lines[position], "fixture row does not hold %r" % old
        lines[position] = lines[position].replace(old, new, 1)
    return edit


def _controls():
    """(name, todo_text, expected_rc, must_contain, must_not_contain)."""
    controls = []
    controls.append(("tabela de 500 linhas em 10 colunas passa",
                     _table(), 0, "ok (500 linhas de dados", None))
    controls.append(("499 linhas reprovam pelo piso",
                     _table(PISO_LINHAS_DADOS - 1), 1, "piso: 499 linhas de dados", None))
    controls.append(("barra crua na descricao reprova (11 colunas)",
                     _table(edit=_replace_row(250, " descricao |", " descricao | x |")),
                     1, "11 colunas, esperado 10", None))
    controls.append(("barra crua dentro de crase reprova (crase nao protege)",
                     _table(edit=_replace_row(250, " descricao |", " `a|b` |")),
                     1, "11 colunas, esperado 10", None))
    controls.append(("barra escapada dentro de crase NAO reprova",
                     _table(edit=_replace_row(250, " descricao |", " `a\\|b` |")),
                     0, "ok (500 linhas de dados", None))
    controls.append(("coluna a menos reprova (9 colunas)",
                     _table(edit=_replace_row(250, " descricao |", ""))
                     , 1, "9 colunas, esperado 10", None))
    controls.append(("cabecalho com 9 colunas reprova",
                     _table(header="| WSJF | ID | Onda | Grupo | Descricao Tecnica | Prioridade "
                                   "| Pre-requisito | Dificuldade | Status |"),
                     1, "cabecalho: 9 colunas, esperado 10", None))
    controls.append(("linha em branco dentro da tabela reprova",
                     _table(edit=lambda lines: lines.insert(6 + 100, "")),
                     1, "linha em branco dentro da tabela", None))
    controls.append(("segunda tabela depois de linha em branco reprova",
                     _table(edit=lambda lines: lines[-1:] == [""] and lines.extend(
                         ["", "| a | b |", "| - | - |"])),
                     1, "depois de linha em branco", None))
    controls.append(("texto depois da ultima linha reprova (EOF)",
                     _table(edit=lambda lines: lines.extend(["", "texto solto"])),
                     1, "conteudo depois da ultima linha da tabela", None))
    controls.append(("linha que termina em barra escapada reprova",
                     _table(edit=lambda lines: lines.__setitem__(
                         6 + 3, lines[6 + 3][:-1] + "\\|")),
                     1, "nao termina em barra nao escapada", None))
    controls.append(("sem o cabecalho da tabela reprova",
                     "# sem tabela\n", 1, "cabecalho '## TABELA UNIFICADA' nao encontrado", None))
    return controls


def selftest():
    failures = []
    controls = _controls()
    for name, todo, expected_rc, must, must_not in controls:
        rc, lines = run_gate(todo)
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
        print("check_todo_table_shape.py --selftest: FALHOU (%d de %d controles)"
              % (len(failures), len(controls)), file=sys.stderr)
        return 1
    print("check_todo_table_shape.py --selftest: os %d controles OK" % len(controls))
    return 0


def main(argv):
    if argv and argv[0] == "--selftest":
        return selftest()
    root = argv[0] if argv else os.getcwd()
    todo_path = os.path.join(root, TODO_NAME)
    try:
        with open(todo_path, "r", encoding="utf-8") as handle:
            todo_text = handle.read()
    except OSError as exc:
        print("check_todo_table_shape: FALHOU, nao consegui ler %s: %s" % (todo_path, exc),
              file=sys.stderr)
        return 1
    rc, lines = run_gate(todo_text)
    for line in lines:
        print(line, file=sys.stderr if rc else sys.stdout)
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
