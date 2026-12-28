#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
# check_display_passkey_link.sh - DISPLAY-PASSKEY-CONTROL: the permanent
# NEGATIVE control of the display passkey. A consumer translation unit,
# given only the PUBLIC headers, must COMPILE and must FAIL TO LINK
# against the public shared library, and the link failure must name
# glintfx::display_internal_access::get. A link that succeeds means the
# passkey leaked into the public surface again (the defect DISPLAY-
# PASSKEY measured and fixed: an inline accessor in the public header).
#
# Same shape as check_pkgconfig.sh's assert_probe_links_without_wayland_
# client_fails: the negative is the LINK, and the compile must succeed
# first so a syntax error can never pass for "linked and failed as
# expected" (GL-40). The link error is matched on the mangled symbol
# name, not on the message text, so it works in any locale.
#
# Scope: only meaningful when the library is SHARED (BUILD_SHARED_LIBS=ON).
# Measured on DISPLAY-PASSKEY-CONTROL: with BUILD_SHARED_LIBS=OFF the
# static archive carries the symbol and a consumer that also links the
# Wayland libraries LINKS and resolves it - so this control is
# registered only in the shared build (tests/CMakeLists.txt).
#
# usage: check_display_passkey_link.sh <cxx> <include_dir> <generated_include_dir> <shared_library> <probe_src> <scratch_dir>
set -eu

fail() {
    echo "check_display_passkey_link.sh: FAIL: $*" >&2
    exit 1
}

[ "$#" -eq 6 ] || fail "usage: check_display_passkey_link.sh <cxx> <include_dir> <generated_include_dir> <shared_library> <probe_src> <scratch_dir>"
cxx="$1"
include_dir="$2"
generated_include_dir="$3"
library="$4"
probe_src="$5"
scratch="$6"

[ -f "$library" ] || fail "shared library not found: $library"
[ -f "$probe_src" ] || fail "probe source not found: $probe_src"
mkdir -p "$scratch"
obj="$scratch/display_passkey_negative_probe.o"
bin="$scratch/display_passkey_negative_probe"
err="$scratch/display_passkey_negative_probe.link.err"
rm -f "$obj" "$bin" "$err"

"$cxx" -std=c++23 -O0 -I"$include_dir" -I"$generated_include_dir" -c "$probe_src" -o "$obj" \
    || fail "the probe does not COMPILE with the public headers alone; a compile error is not the negative control"
[ -f "$obj" ] || fail "compile reported success but produced no object: $obj"

if "$cxx" "$obj" "$library" -o "$bin" 2>"$err"; then
    fail "the probe LINKED against the public shared library: glintfx::display_internal_access::get is reachable from a consumer again (passkey leaked into the public surface)"
fi

if ! grep 'display_internal_access::get' "$err" >/dev/null 2>&1; then
    fail "the link failed, but NOT on glintfx::display_internal_access::get; see $err"
fi

echo "check_display_passkey_link.sh: negative control confirmed - a consumer with only the public headers fails to link on glintfx::display_internal_access::get against the shared library, as expected"
