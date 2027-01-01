#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# diag_registry.py - the generator of the diagnostic registry (DIAG-D1,
# docs/decisions/adr-registro-de-diagnosticos.md).
#
# The single source is one file per identifier, docs/diagnostics/GFnnnn.md: a header between two
# `---` lines, one `key: value` per line (NOT YAML: a YAML reader is a third-party package,
# GODS_LAWS.md GL-07), then a markdown body with the long explanation. From those files this script
# renders, and the repository commits:
#
#   include/glintfx/core/diag/id.hpp   the public enum, one enumerator per identifier
#   src/core/diag/table.cpp            the table compiled into the library
#   docs/diagnostics/README.md         the index
#
# Building the library does not run this script. tests/tools/check_diag_registry.py fails when a
# committed output is not what is rendered here.
#
# Usage:
#   diag_registry.py --write <repo-root>
#   diag_registry.py --check <repo-root>
#
# Standard library only (GL-07).

import re
import sys
from pathlib import Path

SCRIPT_NAME = "diag_registry.py"
SOURCE_DIR = "docs/diagnostics"
INDEX = "docs/diagnostics/README.md"
ID_HEADER = "include/glintfx/core/diag/id.hpp"
TABLE_SOURCE = "src/core/diag/table.cpp"
URL_BASE = "https://github.com/petrinhu/GlintFx/wiki/"

REQUIRED_KEYS = ("id", "name", "code", "severity", "message", "help", "since", "status")
OPTIONAL_KEYS = {"excerpt": "allowed"}
# The text of each level of gltfx_log_severity (include/glintfx/core/log/severity.hpp).
CHOICES = {
    "severity": ("trace", "debug", "info", "warning", "error", "critical"),
    "status": ("active", "retired"),
    "excerpt": ("allowed", "never"),
}
RETIRED_NOTE = "no longer emitted"

_FILE_NAME = re.compile(r"^GF\d{4}\.md$")
_TOKEN = re.compile(r"^[a-z][a-z0-9]*(_[a-z0-9]+)*$")
_SINCE = re.compile(r"^\d+\.\d+\.\d+\.\d+$")
_PRINTABLE = re.compile(r"^[\x20-\x7e]+$")


# --- reading one file ------------------------------------------------------


def split_header(text):
    """(header lines, body) of a registry file, or (None, '') when the header is not closed."""
    lines = text.splitlines()
    if not lines or lines[0] != "---" or "---" not in lines[1:]:
        return None, ""
    end = lines.index("---", 1)
    return lines[1:end], "\n".join(lines[end + 1:]).strip()


def parse_header(name, lines):
    """({key: value}, errors). An unknown or repeated key is an error, never skipped."""
    fields, errors = {}, []
    for line in lines:
        key, separator, value = line.partition(": ")
        if not separator or not value.strip():
            errors.append(f"{name}: header line is not 'key: value': {line!r}")
        elif key not in REQUIRED_KEYS and key not in OPTIONAL_KEYS:
            errors.append(f"{name}: unknown key {key!r}")
        elif key in fields:
            errors.append(f"{name}: repeated key {key!r}")
        else:
            fields[key] = value.strip()
    errors += [f"{name}: missing key {key!r}" for key in REQUIRED_KEYS if key not in fields]
    return fields, errors


def value_errors(name, entry):
    """What is wrong with the values of a header that has every key."""
    errors = [f"{name}: {key} must be one of {', '.join(allowed)}"
              for key, allowed in CHOICES.items() if entry[key] not in allowed]
    for key in ("name", "code"):
        if not _TOKEN.match(entry[key]) or entry[key] == "unknown":
            errors.append(f"{name}: {key} must be a snake_case token other than 'unknown'")
    for key in ("message", "help"):
        if not _PRINTABLE.match(entry[key]):
            errors.append(f"{name}: {key} must be printable ASCII")
    if entry["message"][0].isupper() or entry["message"].endswith("."):
        errors.append(f"{name}: message starts in lower case and has no final period")
    if not _SINCE.match(entry["since"]):
        errors.append(f"{name}: since must be a version A.B.C.D")
    if not entry["body"]:
        errors.append(f"{name}: the explanation (body) is empty")
    if entry["status"] == "retired" and RETIRED_NOTE not in entry["body"]:
        errors.append(f"{name}: a retired identifier says {RETIRED_NOTE!r} in its body")
    return errors


def load_entry(path):
    """(entry or None, errors) of one registry file."""
    name = path.name
    lines, body = split_header(path.read_text(encoding="utf-8"))
    if lines is None:
        return None, [f"{name}: the header must sit between two '---' lines, from line 1"]
    fields, errors = parse_header(name, lines)
    if errors:
        return None, errors
    entry = {**OPTIONAL_KEYS, **fields, "body": body, "file": name}
    return entry, value_errors(name, entry)


# --- the registry as a whole ----------------------------------------------


def repeated_errors(entries):
    errors = []
    for key, label in (("id", "number"), ("name", "name")):
        seen = {}
        for entry in entries:
            if entry[key] in seen:
                errors.append(f"{entry['file']}: repeated {label} {entry[key]!r}, "
                              f"also in {seen[entry[key]]}")
            seen.setdefault(entry[key], entry["file"])
    return errors


def file_name_errors(entries):
    return [f"{e['file']}: id {e['id']!r} does not match the file name" for e in entries
            if e["file"] != f"{e['id']}.md" or e["id"] == "GF0000"]


def load_registry(root):
    """(entries sorted by number, errors). An entry whose header cannot be read is left out."""
    directory = Path(root) / SOURCE_DIR
    if not directory.is_dir():
        return [], [f"{SOURCE_DIR}: directory missing"]
    entries, errors = [], []
    for path in sorted(directory.iterdir()):
        if path.name == "README.md":
            continue
        if not _FILE_NAME.match(path.name):
            errors.append(f"{path.name}: only GFnnnn.md files and README.md live in {SOURCE_DIR}")
            continue
        entry, entry_errors = load_entry(path)
        errors += entry_errors
        if entry is not None:
            entries.append(entry)
    errors += repeated_errors(entries) + file_name_errors(entries)
    return sorted(entries, key=lambda e: (e["id"], e["file"])), errors


# --- rendering -------------------------------------------------------------


_ID_HEADER_TOP = """\
// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// core/diag/id.hpp - the identifiers of the glintfx diagnostics. GENERATED from the diagnostic
// registry: do not edit by hand.
//
// One identifier names one CAUSE of a refusal, not one place in the code. The value of an
// enumerator is its public number: GF3012 is 3012, and 0 is unknown.
//
// APPEND-ONLY CONTRACT: once published, a number and its name never change and are never given
// another meaning. A retired identifier stays here. Compare the identifier, never the text that
// core/diag/lookup.hpp returns for it: the message, the help and the URL may be reworded.

namespace glintfx {

// NOLINTNEXTLINE(performance-enum-size) reason: 32 bits, the width of gltfx_err_code, is ABI
enum class gltfx_diag_id : std::uint32_t {
    unknown = 0,
"""

_ID_HEADER_BOTTOM = """\
};

} // namespace glintfx
"""


def number_of(entry):
    return int(entry["id"][2:])


def render_id_header(entries):
    rows = "".join(f"    // {e['id']}\n    {e['name']} = {number_of(e)},\n" for e in entries)
    return _ID_HEADER_TOP + rows + _ID_HEADER_BOTTOM


def literal(text):
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def render_row(entry):
    return (f"    {{gltfx_diag_id::{entry['name']}, gltfx_err_code::{entry['code']},\n"
            f"     {literal(entry['name'])}, {literal(entry['id'])},\n"
            f"     {literal(entry['message'])},\n"
            f"     {literal(entry['help'])},\n"
            f"     {literal(URL_BASE + entry['id'])}}},\n")


_TABLE_TOP = """\
// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "table.hpp"

#include <array>

// GENERATED by tools/diag_registry.py from docs/diagnostics/: do not edit by hand.

namespace glintfx::core {

namespace {

// One row per identifier, as the generator writes it.
// clang-format off
"""

_TABLE_BOTTOM = """\
}};
// clang-format on

} // namespace

std::span<const diag_entry> diag_table() noexcept { return k_entries; }

} // namespace glintfx::core
"""


def render_table(entries):
    opening = f"constexpr std::array<diag_entry, {len(entries)}> k_entries{{{{\n"
    return _TABLE_TOP + opening + "".join(render_row(e) for e in entries) + _TABLE_BOTTOM


_INDEX_TOP = """\
<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->
<!-- GENERATED by tools/diag_registry.py: do not edit by hand. -->

# Diagnostic identifiers

One identifier names one cause of a refusal. A program compares the identifier
(`glintfx::gltfx_diag_id`) or its name; a person searches its number. A published number and name
never change and are never reused. The message and the help text may be reworded.

In this version no error carries an identifier yet: the queries of
`glintfx/core/diag/lookup.hpp` take the enumerator.

To add one, write `GFnnnn.md` in this folder, run `python3 tools/diag_registry.py --write .` and
append its line to `tests/diag_frozen_ids.txt`.

| Number | Name | Error code | Status | Message |
|---|---|---|---|---|
"""


def render_index(entries):
    rows = "".join(
        f"| [{e['id']}]({e['id']}.md) | `{e['name']}` | `{e['code']}` | {e['status']} | "
        f"{e['message'].replace('|', chr(92) + '|')} |\n" for e in entries)
    return _INDEX_TOP + rows


def render_outputs(entries):
    return {ID_HEADER: render_id_header(entries), TABLE_SOURCE: render_table(entries),
            INDEX: render_index(entries)}


def stale_outputs(root, entries):
    """One message per generated file that differs from what the registry renders. The line
    endings of the checkout are not compared (text mode reads CRLF as LF)."""
    stale = []
    for relative, expected in render_outputs(entries).items():
        path = Path(root) / relative
        if not path.is_file() or path.read_text(encoding="utf-8") != expected:
            stale.append(f"{relative}: out of date; run {SCRIPT_NAME} --write")
    return stale


def write_outputs(root, entries):
    for relative, content in render_outputs(entries).items():
        path = Path(root) / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8", newline="\n")


def main(argv):
    if len(argv) != 3 or argv[1] not in ("--write", "--check"):
        print(f"usage: {SCRIPT_NAME} --write|--check <repo-root>", file=sys.stderr)
        return 2
    mode, root = argv[1], Path(argv[2])
    entries, errors = load_registry(root)
    if not entries:
        errors.append("ZERO identifiers read from the registry")
    if not errors and mode == "--write":
        write_outputs(root, entries)
    if not errors and mode == "--check":
        errors = stale_outputs(root, entries)
    for error in errors:
        print(f"{SCRIPT_NAME}: {error}", file=sys.stderr)
    print(f"{SCRIPT_NAME}: {mode[2:]}: {len(entries)} identifier(s), {len(errors)} error(s)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
