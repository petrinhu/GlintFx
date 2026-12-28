// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/err.hpp>
#include <glintfx/platform/loop/loop.hpp>

// platform/loop/loop_callbacks_validation.hpp - LOOP-RUN fatia 6a
// (docs/plano-w6b-fatias-6-8.md D-W6b-43, GODS_LAWS.md GL-17/GL-19/GL-22):
// the ONE place gltfx_loop::run() (a later fatia, 6b) checks a
// gltfx_loop_callbacks before ever calling into any of them - the same
// "validated once, common to every caller" shape src/platform/window/
// window_desc_validation.hpp's own header comment already documents
// one directory over.
//
// THE ORDER IS THE CONTRACT (D-W6b-43, docs/plano-w6b-fatias-6-8.md
// sec. 3.2, P9): on_frame empty is checked FIRST, then on_render
// empty, then destroy_context non-empty WITH context null. on_event
// is optional and never refused (a filled one is called once per event
// of the step). destroy_context non-empty
// WITH a context null is the last check (LOOP-CALLBACK-THROW's own S1a appended this check
// last, after the three that already shipped, so a caller upgrading
// from a version without this field never sees its own violation
// reordered ahead of one it already knew about; LOOP-CONTEXT-
// OWNERSHIP's own S1b, docs/plano-loop-callbacks.md sec. 3.2/
// D-LF-7, narrowed WHAT this last check refuses - destroy_context WITH
// a context is no longer refused here at all, see this file's own
// .cpp for what honors it now) - a caller with more than one violation
// always sees the SAME field name back, never one that depends on
// which check this file's own implementation happens to run first
// today.

namespace glintfx::platform {

[[nodiscard]] gltfx_rslt<void>
validate_loop_callbacks(const gltfx_loop_callbacks &callbacks) noexcept;

} // namespace glintfx::platform
