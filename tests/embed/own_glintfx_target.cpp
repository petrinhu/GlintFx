// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

// own_glintfx_target.cpp - the only source of the consumer's OWN
// `glintfx` target (FIX-CONSUMO-2, achado QA-3). Content is irrelevant;
// what matters is that a target with this exact bare name builds
// alongside glintfx's own library without colliding (see
// EMBED_OWN_GLINTFX_TARGET in CMakeLists.txt, in this directory).

namespace embed_consumer {

int own_target_symbol() { return 0; }

} // namespace embed_consumer
