#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_display_passkey_static.sh - static half of the display passkey control.
# The shared half (check_display_passkey_link.sh) proves that a consumer with
# only the public headers cannot link against the shared library. The static
# archive has no dynamic export table, so that proof says nothing about it.
# This script measures the static half and PRINTS the result; it never assumes it.
#
# Two named outcomes, both printed:
#   RESULTADO ESTATICO: LIGOU      the consumer linked against the archive and
#                                  the passkey resolved from the archive.
#   RESULTADO ESTATICO: NAO LIGOU  the link failed, and the only undefined
#                                  reference is display_internal_access::get.
# A result is only reported when the measurement is sound: the archive defines
# the passkey, the probe object references it, and the link line is correct.
# Anything else is a failure of the measurement, not a result, and each case
# fails with its own message.
#
# Whether LIGOU is acceptable is a policy decision for the maintainer: the
# promise "a consumer does not reach the passkey" holds only for the shared
# build if the static outcome is LIGOU. This script does not decide it.
#
# The link runs under LC_ALL=C so the diagnostics are English and the
# "undefined reference" count does not depend on the locale. The passkey is
# matched on the demangled symbol name, not on the message text.
#
# Measured on the static build (archive built with BUILD_SHARED_LIBS=OFF): the
# archive defines the passkey, and the probe linked with the transitive
# libraries from `pkg-config --static --libs`, resolving the symbol from the
# archive itself. The test that registers this script is
# display_passkey_static_link_test in tests/CMakeLists.txt; its self-test is
# check_display_passkey_static_selftest.sh.
#
# usage: check_display_passkey_static.sh <cxx> <nm> <include_dir> <generated_include_dir> <static_archive> <pkgconfig_dir> <probe_src> <scratch_dir>
set -eu

fail() {
    echo "check_display_passkey_static.sh: FAIL: $*" >&2
    exit 1
}

[ "$#" -eq 8 ] || fail "usage: check_display_passkey_static.sh <cxx> <nm> <include_dir> <generated_include_dir> <static_archive> <pkgconfig_dir> <probe_src> <scratch_dir>"
cxx="$1"
nm_tool="$2"
include_dir="$3"
generated_include_dir="$4"
archive="$5"
pkgconfig_dir="$6"
probe_src="$7"
scratch="$8"
pkgconfig="${PKG_CONFIG:-pkg-config}"

[ -f "$archive" ] || fail "static archive not found: $archive"
[ -f "$probe_src" ] || fail "probe source not found: $probe_src"
mkdir -p "$scratch"

# Sweep: count the defined symbols of the archive. Zero is a failure.
defs="$scratch/defined_symbols.txt"
rm -f "$defs"
"$nm_tool" -C --defined-only "$archive" > "$defs" \
    || fail "nm could not list the defined symbols of $archive"
total=$(grep -cE '^[0-9a-fA-F]+ [A-Za-z] ' "$defs" || true)
[ "$total" -gt 0 ] || fail "varreu 0 simbolos definidos em $archive: nothing to prove against (empty sweep)"
passkey_defs=$(grep -c 'display_internal_access::get' "$defs" || true)
[ "$passkey_defs" -gt 0 ] || fail "the archive does not define display_internal_access::get: nothing to link against"
echo "display_passkey_static: varreu $total simbolos definidos em $archive; passkey definido no .a: $passkey_defs"

# Transitive libraries of the static link: the --static line without the
# glintfx library itself (the archive is passed explicitly) and without -L.
static_line=$(PKG_CONFIG_PATH="$pkgconfig_dir" "$pkgconfig" --static --libs glintfx) \
    || fail "pkg-config could not give the --static libs of glintfx in $pkgconfig_dir"
set --
for tok in $static_line; do
    case "$tok" in
        -lglintfx|-L*) ;;
        *) set -- "$@" "$tok" ;;
    esac
done
[ "$#" -gt 0 ] || fail "pkg-config gave no transitive libraries for the static link (line: '$static_line')"

obj="$scratch/display_passkey_static_probe.o"
bin="$scratch/display_passkey_static_probe"
err="$scratch/display_passkey_static_probe.link.err"
rm -f "$obj" "$bin" "$err"

"$cxx" -std=c++23 -O0 -I"$include_dir" -I"$generated_include_dir" -c "$probe_src" -o "$obj" \
    || fail "the probe does not COMPILE with the public headers alone; a compile error is not a static result"
[ -f "$obj" ] || fail "compile reported success but produced no object: $obj"

# The probe must actually reference the passkey, or no link result counts for it.
undef_list="$scratch/probe_undefined.txt"
"$nm_tool" -C -u "$obj" > "$undef_list" \
    || fail "nm could not list the undefined symbols of the probe object $obj"
refs=$(grep -c 'display_internal_access::get' "$undef_list" || true)
[ "$refs" -gt 0 ] || fail "the probe object does not reference display_internal_access::get: the probe does not exercise the passkey, so no link result counts"

if LC_ALL=C "$cxx" "$obj" "$archive" "$@" -o "$bin" 2>"$err"; then
    [ -f "$bin" ] || fail "link reported success but produced no binary: $bin"
    echo "display_passkey_static: RESULTADO ESTATICO: LIGOU - the consumer with only public headers linked against the archive and resolved display_internal_access::get from it (policy decision: líder)"
    exit 0
fi

undef=$(grep -c 'undefined reference to' "$err" || true)
[ "$undef" -gt 0 ] || fail "the link failed with NO 'undefined reference' line: bad link line, not a static result; see $err"
pk=$(grep 'undefined reference to' "$err" | grep -c 'display_internal_access::get' || true)
other=$((undef - pk))
[ "$other" -eq 0 ] || fail "the link failed on $other reference(s) to a symbol other than the passkey: bad link line, not a static result; see $err"
echo "display_passkey_static: RESULTADO ESTATICO: NAO LIGOU - the only unresolved symbol is display_internal_access::get ($pk reference(s))"
exit 0
