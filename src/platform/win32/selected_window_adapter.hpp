// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "platform/win32/window_adapter.hpp"

// selected_window_adapter.hpp - WL-WINDOW-HANDLE, the exact win32/
// sibling of src/platform/wayland/selected_window_adapter.hpp (GODS_
// LAWS.md GL-19 item 2: "adaptador escolhido na compilação"). src/
// platform/CMakeLists.txt only add_subdirectory()s this win32/
// directory under elseif(WIN32) - a build that never enters this
// directory never sees this alias, and there is no #ifdef inside any
// function body picking between backends anywhere in this project
// (GODS_LAWS.md GL-19 armadilha 3). This file is the win32/ sibling the
// Wayland header's own comment promised a future backend would
// provide, aliasing ITS OWN adapter - the Wayland file was never
// edited to make room for it.
namespace glintfx::platform {

using selected_window_adapter = win32_window_adapter;

} // namespace glintfx::platform
