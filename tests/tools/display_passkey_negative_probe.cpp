// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
//
// display_passkey_negative_probe.cpp - DISPLAY-PASSKEY-CONTROL: a consumer
// translation unit that sees ONLY the public headers and calls the internal
// passkey glintfx::display_internal_access::get() itself. The control is
// the LINK, never the compile: the declaration is public, the definition is
// deliberately not exported (display_facade.cpp, no GLINTFX_API), so a
// consumer that reaches for it must fail with an undefined reference to
// display_internal_access::get. If this probe links, the passkey leaked
// into the public surface again (the defect the DISPLAY-PASSKEY fatia
// measured and fixed).
//
// The probe never runs: its only job is to force the call to be emitted.
// The gltfx_display argument is a placeholder storage block that is never
// constructed, because the link is expected to fail before any run.

#include <glintfx/platform/window/display.hpp>

namespace {

// Forces the call to display_internal_access::get to be emitted. It is
// reachable from main() below, so no linker gc can hide the reference.
int reach_passkey(glintfx::gltfx_display &display) {
    return glintfx::display_internal_access::get(display) != nullptr ? 1 : 0;
}

} // namespace

int main() {
    alignas(glintfx::gltfx_display) unsigned char placeholder[sizeof(glintfx::gltfx_display)] = {};
    return reach_passkey(*reinterpret_cast<glintfx::gltfx_display *>(placeholder));
}
