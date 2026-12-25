#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# extract_fixture_recipe.py - copies, byte for byte, the build subcommands of the fixture
# targets listed in TARGETS out of tests/container/Containerfile (the Fedora recipe, the single
# source of truth) and writes them to a generated shell script. The Containerfile is never
# edited, and no list of sources is duplicated here: the subcommands are found in the text itself.
#
# Usage:
#   python3 -I tests/container/extract_fixture_recipe.py [--containerfile PATH] [--out PATH]
#   python3 -I tests/container/extract_fixture_recipe.py --selftest
#
# Every requested target must match exactly one subcommand. A target that matches none is
# "alvo ausente", one that matches two or more is "alvo repetido", and an empty target list or
# an empty scan of RUN blocks is refused too (GODS_LAWS.md GL-40: an empty scan never passes).

import argparse
import os
import re
import sys

REPO_CONTAINERFILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Containerfile")

# (name, kind). kind "output": the subcommand that holds `-o /build/<name>`.
# kind "scanner": the wayland-scanner subcommand whose last token is `/build/<name>`.
TARGETS = (
    ("input_parity_test", "output"),
    ("window_input_facade_test", "output"),
    ("wire_relay_bin", "output"),
    ("fake-input-protocol.o", "output"),
    ("xdg-shell-protocol.o", "output"),
    ("fake-input-client-protocol.h", "scanner"),
    ("fake-input-protocol.c", "scanner"),
    ("xdg-shell-protocol.c", "scanner"),
)


def read_text(path):
    with open(path, encoding="utf-8") as handle:
        return handle.read()


def selftest():
    failures = []
    real_text = read_text(REPO_CONTAINERFILE)

    # Positive control: the real Containerfile gives one verbatim subcommand per target.
    real = extract_recipe(real_text, TARGETS)
    if real.errors:
        failures.append(f"positivo: erros inesperados {real.errors}")
    if real.run_blocks == 0:
        failures.append("positivo: varredura vazia no Containerfile real")
    if real.resolved != len(TARGETS) or len(real.chunks) != len(TARGETS):
        failures.append(
            f"positivo: esperados {len(TARGETS)} alvos e subcomandos, "
            f"vieram {real.resolved} e {len(real.chunks)}"
        )
    script = render_script(real.chunks)
    for chunk in real.chunks:
        if chunk not in real_text:
            failures.append(f"positivo: subcomando nao e' texto do Containerfile: {chunk[:60]!r}")
        if chunk not in script:
            failures.append(f"positivo: subcomando perdido no script gerado: {chunk[:60]!r}")

    # Negative control: a target that is not in the recipe is refused by name.
    missing = extract_recipe(real_text, TARGETS + (("alvo_que_nao_existe", "output"),))
    if not any("alvo ausente: alvo_que_nao_existe" in error for error in missing.errors):
        failures.append(f"negativo: alvo ausente nao reprovou: {missing.errors}")

    # Negative control: a target that matches twice is refused by name (synthetic text).
    dup_text = "FROM x AS a\nRUN gcc a.c -o /build/alvo_dup\nRUN gcc b.c -o /build/alvo_dup\n"
    dup = extract_recipe(dup_text, (("alvo_dup", "output"),))
    if not any("alvo repetido: alvo_dup" in error for error in dup.errors):
        failures.append(f"negativo: alvo repetido nao reprovou: {dup.errors}")

    # Negative control: an empty target list is refused.
    empty = extract_recipe(real_text, ())
    if not empty.errors or empty.chunks:
        failures.append("negativo: lista de alvos vazia nao reprovou")

    # Empty-scan control: a file with no RUN block is refused, not reported as success.
    scan = extract_recipe("FROM x\n", TARGETS)
    if not any("varredura vazia" in error for error in scan.errors):
        failures.append(f"varredura vazia nao reprovou: {scan.errors}")

    if failures:
        for failure in failures:
            print(f"FALHA: {failure}", file=sys.stderr)
        return 1
    print("autoteste ok: positivo, alvo ausente, alvo repetido, lista vazia e varredura vazia")
    return 0


def main(argv):
    parser = argparse.ArgumentParser(description="Extract the fixture build subcommands from the Fedora Containerfile.")
    parser.add_argument("--containerfile", default=REPO_CONTAINERFILE)
    parser.add_argument("--out")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args(argv)
    if args.selftest:
        return selftest()

    result = extract_recipe(read_text(args.containerfile), TARGETS)
    print(
        f"alvos pedidos {result.requested}, extraidos {result.resolved}, "
        f"subcomandos {len(result.chunks)}",
        file=sys.stderr,
    )
    print(f"blocos RUN varridos {result.run_blocks}", file=sys.stderr)
    if result.errors:
        for error in result.errors:
            print(f"ERRO: {error}", file=sys.stderr)
        return 1
    script = render_script(result.chunks)
    if args.out:
        with open(args.out, "w", encoding="utf-8") as handle:
            handle.write(script)
    else:
        sys.stdout.write(script)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
