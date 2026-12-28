#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_rng_exports.py - proves that the generator of core/rng.hpp is compiled into the library
# (RNG-COMPILED-FN, GODS_LAWS.md GL-20, GL-40). Two modes:
#
#   check_rng_exports.py <library>             the library defines every exported symbol of the
#                                              lists below with type T (shared: nm -D; static: nm).
#   check_rng_exports.py --header-only <exe>   the header-only copies of every function are
#                                              emitted under rng_header_only, and no compiled name
#                                              is defined by that executable.
#   check_rng_exports.py --selftest            the positive, negative, overload and empty-sweep
#                                              controls over synthetic nm output; compiles nothing.
#
# A symbol that is inline (W) or missing counts as not found: a W would pass for exported in a
# static archive, where an emitted inline function also shows up. Finding fewer than the expected
# number fails, and finding none fails (GL-40). Each function below does one thing (GL-17).

import argparse
import pathlib
import re
import subprocess
import sys

PCG = "glintfx::gltfx_pcg32&"
XOSHIRO = "glintfx::gltfx_xoshiro256ss&"
U32_SPAN = "unsigned int const"
F32_SPAN = "float const"


def plain(*names):
    """Entries of functions with one signature: the name alone tells them apart."""
    return tuple((name, ()) for name in names)


def per_generator(*names):
    """One entry per generator overload: the generator type is the mark."""
    return tuple((name, (mark,)) for name in names for mark in (PCG, XOSHIRO))


# Each entry is (name, marks): a symbol counts for the entry only when it has the name AND every
# mark, so two overloads of one name are two entries and one never stands in for the other.
PUBLIC_ENTRIES = (
    plain(
        "gltfx_pcg32_next",
        "gltfx_pcg32_seeded",
        "gltfx_splitmix64_next",
        "gltfx_seed_derive",
        "gltfx_xoshiro256ss_seeded",
        "gltfx_xoshiro256ss_next",
        "gltfx_xoshiro256ss_jump",
        "gltfx_pcg32_to_bytes",
        "gltfx_pcg32_from_bytes",
        "gltfx_splitmix64_to_bytes",
        "gltfx_splitmix64_from_bytes",
        "gltfx_xoshiro256ss_to_bytes",
        "gltfx_xoshiro256ss_from_bytes",
    )
    + per_generator("gltfx_rng_f32_unit", "gltfx_rng_f64_unit")
    + tuple(
        ("gltfx_rng_weighted_index", (generator, span))
        for generator in (PCG, XOSHIRO)
        for span in (U32_SPAN, F32_SPAN)
    )
)
UNGUARDED_ENTRIES = per_generator(
    "rng_u32_below_unguarded",
    "rng_u64_below_unguarded",
    "rng_bernoulli_unguarded",
    "rng_i32_between_unguarded",
    "rng_i64_between_unguarded",
)
GUARD_ENTRIES = per_generator(
    "gltfx_rng_u32_below",
    "gltfx_rng_u64_below",
    "gltfx_rng_bernoulli",
    "gltfx_rng_i32_between",
    "gltfx_rng_i64_between",
)
# Templates: never exported; nm prints "void ns::name<...>(generator&, ...)".
TEMPLATE_ENTRIES = per_generator("gltfx_rng_shuffle")
EXPECTED_EXPORTS = len(PUBLIC_ENTRIES) + len(UNGUARDED_ENTRIES)
EXPECTED_HEADER_ONLY = EXPECTED_EXPORTS + len(GUARD_ENTRIES) + len(TEMPLATE_ENTRIES)
MODE_NAMESPACE = "rng_header_only"


def exported_entries():
    """(demangled prefix, marks) of every exported symbol, as nm -C prints them."""
    return [(f"glintfx::{name}(", marks) for name, marks in PUBLIC_ENTRIES] + [
        (f"glintfx::detail::{name}(", marks) for name, marks in UNGUARDED_ENTRIES
    ]


def header_only_entries():
    """(demangled fragment, marks) of every header-only copy, under the inline namespace."""
    called = PUBLIC_ENTRIES + GUARD_ENTRIES + UNGUARDED_ENTRIES
    return [(f"{MODE_NAMESPACE}::{name}(", marks) for name, marks in called] + [
        (f"{MODE_NAMESPACE}::{name}<", marks) for name, marks in TEMPLATE_ENTRIES
    ]


def has_marks(name, marks):
    return all(mark in name for mark in marks)


def entry_label(entry):
    text, marks = entry
    return f"{text} [{', '.join(marks)}]" if marks else text


def nm_command(path):
    """nm invocation for a shared object (dynamic table) or a static archive."""
    if path.suffix == ".a":
        return ["nm", "--defined-only", "-C", str(path)]
    return ["nm", "-D", "--defined-only", "-C", str(path)]


# Every nm letter that is a definition (U is undefined and never counts).
DEFINED_KINDS = "TtWwVvDdBbRrCcGgSsiu"


def defined_lines(nm_text, types):
    """(type, demangled name) of every defined symbol whose type letter is in `types`."""
    found = []
    for line in nm_text.splitlines():
        parts = line.split(maxsplit=2)
        if len(parts) == 3 and parts[1] in types:
            found.append((parts[1], parts[2]))
    return found


def missing_exports(nm_text):
    """Entries with no T (strong, global) definition."""
    names = [name for _kind, name in defined_lines(nm_text, "T")]
    return [
        entry for entry in exported_entries()
        if not any(n.startswith(entry[0]) and has_marks(n, entry[1]) for n in names)
    ]


def count_exact_exports(nm_text):
    """How many of the expected entries appear as a T (strong, global) definition."""
    return EXPECTED_EXPORTS - len(missing_exports(nm_text))


def missing_header_only(nm_text):
    """Header-only entries with no definition under the inline namespace."""
    names = [name for _kind, name in defined_lines(nm_text, "TWt")]
    return [
        entry for entry in header_only_entries()
        if not any(entry[0] in n and has_marks(n, entry[1]) for n in names)
    ]


def count_header_only(nm_text):
    """How many of the header-only copies are defined under the inline namespace."""
    return EXPECTED_HEADER_ONLY - len(missing_header_only(nm_text))


def compiled_leak(nm_text):
    """Any definition of a compiled name in a header-only executable: the header-only side (or a
    translation unit that includes a body) emitted the compiled spelling, strong (T) or inline (W).
    The executable has no business defining it at all, so every defined kind counts."""
    names = [name for _kind, name in defined_lines(nm_text, DEFINED_KINDS)]
    leaks = []
    for name in names:
        for prefix, _marks in exported_entries():
            if name.startswith(prefix):
                leaks.append(name)
        for template, _marks in TEMPLATE_ENTRIES:
            if f"glintfx::{template}<" in name and MODE_NAMESPACE not in name:
                leaks.append(name)
    return sorted(set(leaks))


def run_nm(command):
    result = subprocess.run(command, capture_output=True, text=True, check=False)
    if result.returncode != 0:
        print(f"check_rng_exports.py: nm falhou ({result.returncode}): {' '.join(command)}",
              file=sys.stderr)
        sys.exit(1)
    return result.stdout


def verdict_exports(found, expected):
    if found == 0:
        print(f"check_rng_exports.py: 0 de {expected} simbolos exportados: a funcao nao esta "
              "compilada na biblioteca", file=sys.stderr)
        return 1
    if found != expected:
        print(f"check_rng_exports.py: achou {found} de {expected} simbolos exportados",
              file=sys.stderr)
        return 1
    print(f"check_rng_exports.py: {found} de {expected} simbolos exportados com tipo T")
    return 0


def print_missing(entries):
    for entry in entries:
        print(f"check_rng_exports.py:   falta {entry_label(entry)}", file=sys.stderr)


def check_library(path):
    text = run_nm(nm_command(path))
    verdict = verdict_exports(count_exact_exports(text), EXPECTED_EXPORTS)
    if verdict != 0:
        print_missing(missing_exports(text))
    return verdict


def verdict_header_only(text):
    """Pure verdict over nm output: a leak of a compiled name fails first, then the count."""
    found = count_header_only(text)
    leaks = compiled_leak(text)
    if leaks:
        print("check_rng_exports.py: o executavel so-cabecalho define nomes compilados: "
              + "; ".join(leaks), file=sys.stderr)
        return 1
    if found == 0:
        print("check_rng_exports.py: 0 copias so-cabecalho achadas: o namespace inline nao aparece",
              file=sys.stderr)
        return 1
    if found != EXPECTED_HEADER_ONLY:
        print(f"check_rng_exports.py: achou {found} de {EXPECTED_HEADER_ONLY} copias so-cabecalho",
              file=sys.stderr)
        print_missing(missing_header_only(text))
        return 1
    print(f"check_rng_exports.py: {found} de {EXPECTED_HEADER_ONLY} copias so-cabecalho sob "
          f"{MODE_NAMESPACE}, sem nome compilado")
    return 0


def check_header_only(path):
    return verdict_header_only(run_nm(["nm", "--defined-only", "-C", str(path)]))


def synthetic_library(names_with_kind):
    return "".join(f"{i:016x} {kind} {name}\n" for i, (kind, name) in enumerate(names_with_kind))


def synthetic_name(entry):
    """A demangled line that carries the fragment and every mark of one entry."""
    text, marks = entry
    head = text if text.startswith("glintfx::") else f"glintfx::{text}"
    if head.endswith("<"):
        head = f"void {head}std::span<int> >("
    return head + ", ".join(marks) + ")"


def synthetic_entries(entries, weak_index=None):
    return synthetic_library(
        [("W" if i == weak_index else "T", synthetic_name(e)) for i, e in enumerate(entries)])


def export_controls():
    """Positive, one W, one missing overload, short count and empty sweep, over the exports."""
    entries = exported_entries()
    failures = []
    if count_exact_exports(synthetic_entries(entries)) != EXPECTED_EXPORTS:
        failures.append("controle positivo: os T esperados nao foram contados")
    if count_exact_exports(synthetic_entries(entries, weak_index=0)) != EXPECTED_EXPORTS - 1:
        failures.append("controle negativo: um W nao derrubou a contagem")
    if count_exact_exports("") != 0:
        failures.append("varredura vazia: contou simbolo do nada")
    # The overload control: drop the float-span overload; the same name stays in the other one.
    overload = [e for e in entries
                if not (e[0].endswith("weighted_index(") and e[1] == (XOSHIRO, F32_SPAN))]
    if verdict_exports(count_exact_exports(synthetic_entries(overload)), EXPECTED_EXPORTS) == 0:
        failures.append("controle de sobrecarga: uma sobrecarga ausente passou como verde")
    if verdict_exports(count_exact_exports(synthetic_entries(entries[:-1])), EXPECTED_EXPORTS) == 0:
        failures.append("contagem curta de exports passou como verde")
    return failures


def header_only_controls():
    """Positive, empty sweep, leaked compiled name (plain and template) and short count."""
    entries = header_only_entries()
    ok = synthetic_entries(entries)
    failures = []
    if count_header_only(ok) != EXPECTED_HEADER_ONLY:
        failures.append("controle positivo so-cabecalho: copias nao contadas")
    if count_header_only("") != 0:
        failures.append("varredura vazia so-cabecalho: contou simbolo do nada")
    leaked = ok + "0000000000000099 T glintfx::gltfx_pcg32_next(glintfx::gltfx_pcg32&)\n"
    if verdict_header_only(leaked) == 0:
        failures.append("controle negativo so-cabecalho: nome compilado T vazado passou como verde")
    template = ok + ("0000000000000098 W void glintfx::gltfx_rng_shuffle<std::span<int> >("
                     "glintfx::gltfx_pcg32&)\n")
    if verdict_header_only(template) == 0:
        failures.append("controle negativo so-cabecalho: template compilado vazado passou")
    if verdict_header_only(synthetic_entries(entries[:-1])) == 0:
        failures.append("copias so-cabecalho a menos passaram como verde")
    return failures


def selftest():
    failures = export_controls() + header_only_controls()
    if failures:
        for line in failures:
            print("check_rng_exports.py selftest: " + line, file=sys.stderr)
        return 1
    print("check_rng_exports.py selftest: controles ok (exports: positivo, W, varredura vazia, "
          "sobrecarga ausente, contagem curta; so-cabecalho: positivo, varredura vazia, dois "
          "vazamentos, contagem curta)")
    return 0


def main(argv):
    parser = argparse.ArgumentParser(description="Symbol gate of the core/rng exports (GL-40).")
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--header-only", action="store_true")
    parser.add_argument("path", nargs="?")
    args = parser.parse_args(argv)
    if args.selftest:
        return selftest()
    if args.path is None:
        parser.error("falta o caminho da biblioteca ou do executavel")
    path = pathlib.Path(args.path)
    if not path.is_file():
        print(f"check_rng_exports.py: nao achei o arquivo {path}", file=sys.stderr)
        return 1
    if args.header_only:
        return check_header_only(path)
    return check_library(path)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
