// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <string_view>

#include <glintfx/platform/input/physical_key.hpp>

#include "platform/input/physical_key_list.hpp"

namespace glintfx {

// One case per enumerator, generated from the list in physical_key_list.hpp. There is no default:
// an enumerator missing from the list makes -Wswitch an error (-Werror), on GCC and on Clang.
// The return after the switch answers for a value that is not an enumerator at all.
std::string_view gltfx_physical_key_name(gltfx_physical_key key) noexcept {
    switch (key) {
#define GLINTFX_KEY_NAME_CASE(name)                                                                \
    case gltfx_physical_key::name:                                                                 \
        return std::string_view{#name};
        GLINTFX_PHYSICAL_KEY_LIST(GLINTFX_KEY_NAME_CASE)
#undef GLINTFX_KEY_NAME_CASE
    }
    return "unknown";
}

} // namespace glintfx
