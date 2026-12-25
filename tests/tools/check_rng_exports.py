#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_rng_exports.py - proves that the generator of core/rng.hpp is compiled into the library
# (RNG-COMPILED-FN, GODS_LAWS.md GL-20, GL-40). Two modes:
#
#   check_rng_exports.py <library>             the library defines the 18 exported symbols with
#                                              type T (shared: nm -D; static: nm).
#   check_rng_exports.py --header-only <exe>   the header-only copies of the 21 functions are
#                                              emitted under rng_header_only, and no compiled name
#                                              is defined by that executable.
#   check_rng_exports.py --selftest            the three controls (positive, negative, empty sweep)
#                                              over synthetic nm output; compiles nothing.
#
# A symbol that is inline (W) or missing counts as not found: a W would pass for exported in a
# static archive, where an emitted inline function also shows up. Finding fewer than the expected
# number fails, and finding none fails (GL-40). Each function below does one thing (GL-17).

import argparse
import pathlib
import re
import subprocess
import sys

PUBLIC_NAMES = (
    "gltfx_pcg32_next",
    "gltfx_pcg32_seeded",
    "gltfx_splitmix64_next",
    "gltfx_seed_derive",
    "gltfx_xoshiro256ss_seeded",
    "gltfx_xoshiro256ss_next",
    "gltfx_xoshiro256ss_jump",
    "gltfx_rng_f32_unit",
    "gltfx_rng_f64_unit",
    "gltfx_pcg32_to_bytes",
    "gltfx_pcg32_from_bytes",
    "gltfx_splitmix64_to_bytes",
    "gltfx_splitmix64_from_bytes",
    "gltfx_xoshiro256ss_to_bytes",
    "gltfx_xoshiro256ss_from_bytes",
)
UNGUARDED_NAMES = (
    "rng_u32_below_unguarded",
    "rng_u64_below_unguarded",
    "rng_bernoulli_unguarded",
)
GUARD_NAMES = (
    "gltfx_rng_u32_below",
    "gltfx_rng_u64_below",
    "gltfx_rng_bernoulli",
)
EXPECTED_EXPORTS = len(PUBLIC_NAMES) + len(UNGUARDED_NAMES)  # 18
EXPECTED_HEADER_ONLY = EXPECTED_EXPORTS + len(GUARD_NAMES)  # 21
MODE_NAMESPACE = "rng_header_only"


def exported_prefixes():
    """Demangled prefixes of the 18 exported symbols, as nm -C prints them."""
    return [f"glintfx::{name}(" for name in PUBLIC_NAMES] + [
        f"glintfx::detail::{name}(" for name in UNGUARDED_NAMES
    ]


def header_only_prefixes():
    """Demangled fragments of the 21 header-only copies, all under the inline namespace."""
    return [f"{MODE_NAMESPACE}::{name}(" for name in PUBLIC_NAMES + GUARD_NAMES] + [
        f"{MODE_NAMESPACE}::{name}(" for name in UNGUARDED_NAMES
    ]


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


def count_exact_exports(nm_text):
    """How many of the 18 expected names appear as a T (strong, global) definition."""
    names = [name for kind, name in defined_lines(nm_text, "T")]
    return sum(1 for prefix in exported_prefixes() if any(n.startswith(prefix) for n in names))


def count_header_only(nm_text):
    """How many of the 21 header-only copies are defined under the inline namespace."""
    names = [name for _kind, name in defined_lines(nm_text, "TWt")]
    return sum(1 for frag in header_only_prefixes() if any(frag in n for n in names))


def compiled_leak(nm_text):
    """Any definition of a compiled name in a header-only executable: the header-only side (or a
    translation unit that includes a body) emitted the compiled spelling, strong (T) or inline (W).
    The executable has no business defining it at all, so every defined kind counts."""
    names = [name for _kind, name in defined_lines(nm_text, DEFINED_KINDS)]
    leaks = []
    for name in names:
        for prefix in exported_prefixes():
            if name.startswith(prefix):
                leaks.append(name)
    return leaks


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


def check_library(path):
    return verdict_exports(count_exact_exports(run_nm(nm_command(path))), EXPECTED_EXPORTS)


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
        return 1
    print(f"check_rng_exports.py: {found} de {EXPECTED_HEADER_ONLY} copias so-cabecalho sob "
          f"{MODE_NAMESPACE}, sem nome compilado")
    return 0


def check_header_only(path):
    return verdict_header_only(run_nm(["nm", "--defined-only", "-C", str(path)]))


def synthetic_library(names_with_kind):
    return "".join(f"{i:016x} {kind} {name}\n" for i, (kind, name) in enumerate(names_with_kind))


def selftest_exports_text(kind_for_all, count):
    names = [p[:-1] for p in exported_prefixes()][:count]
    return synthetic_library([(kind_for_all, f"{n}(glintfx::gltfx_pcg32&)") for n in names])


def selftest():
    """Positive: 18 strong T names pass. Negative: 17 pass the count but one is W, and 17 fail.
    Empty sweep: no symbol at all fails."""
    failures = []
    positive = synthetic_library(
        [("T", prefix + "x)") for prefix in exported_prefixes()])
    if count_exact_exports(positive) != EXPECTED_EXPORTS:
        failures.append("controle positivo: 18 T nao contados")
    weak = synthetic_library(
        [("W" if i == 0 else "T", prefix + "x)") for i, prefix in enumerate(exported_prefixes())])
    if count_exact_exports(weak) != EXPECTED_EXPORTS - 1:
        failures.append("controle negativo: um W nao derrubou a contagem")
    if count_exact_exports("") != 0:
        failures.append("varredura vazia: contou simbolo do nada")
    header_only_ok = synthetic_library(
        [("T", f"glintfx::{MODE_NAMESPACE}::{n}(x)") for n in
         PUBLIC_NAMES + GUARD_NAMES + UNGUARDED_NAMES])
    if count_header_only(header_only_ok) != EXPECTED_HEADER_ONLY:
        failures.append("controle positivo so-cabecalho: 21 nao contados")
    if count_header_only("") != 0:
        failures.append("varredura vazia so-cabecalho: contou simbolo do nada")
    if verdict_exports(count_exact_exports(selftest_exports_text("T", 17)), EXPECTED_EXPORTS) == 0:
        failures.append("17 de 18 passou como verde")
    # Header-only negative controls: the 21 valid copies plus one compiled name leaked as a strong
    # T (the way a body included in a test unit defines it) must FAIL, and so must a short count.
    leaked = header_only_ok + "0000000000000099 T glintfx::gltfx_pcg32_next(glintfx::gltfx_pcg32&)\n"
    if verdict_header_only(leaked) == 0:
        failures.append("controle negativo so-cabecalho: nome compilado T vazado passou como verde")
    short = synthetic_library(
        [("T", f"glintfx::{MODE_NAMESPACE}::{n}(x)") for n in
         (PUBLIC_NAMES + GUARD_NAMES + UNGUARDED_NAMES)[:-1]])
    if verdict_header_only(short) == 0:
        failures.append("20 de 21 copias so-cabecalho passou como verde")
    if failures:
        for line in failures:
            print("check_rng_exports.py selftest: " + line, file=sys.stderr)
        return 1
    print("check_rng_exports.py selftest: 5 controles ok (positivo, negativo, varredura vazia, "
          "vazamento so-cabecalho e contagem curta)")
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
