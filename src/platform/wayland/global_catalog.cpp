// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/global_catalog.hpp"

#include <algorithm>
#include <new>

// global_catalog.cpp - see global_catalog.hpp's own header comment for
// scope. std::vector<wayland_global> plus linear search, not a map
// keyed by name: this catalog's whole lifetime is "populated by one
// registry roundtrip, read a handful of times, occasionally patched by
// a global_remove event" (fatia B/D's own scope) - a realistic
// compositor's registry burst is a few dozen globals, and a
// std::unordered_map<uint32_t, wayland_global> would spend more on
// hashing/bucket overhead than the linear scans below ever cost at
// this size. Revisit only if a later fatia's own measurement says
// otherwise (GODS_LAWS.md L-33's "regra de 3": no abstraction before
// three real occurrences of a real cost).

namespace glintfx::platform {

bool global_catalog::insert(std::uint32_t name, std::string interface,
                            std::uint32_t version) noexcept {
    // The try/catch lives HERE, at the one place that owns the
    // std::string/std::vector state that can actually throw
    // std::bad_alloc, and converts it into the noexcept-safe bool
    // contract insert()'s own header comment documents. This is an
    // ordinary function with a normal exception-handling contract
    // (unlike registry_global(), the C-callback caller this exists
    // for) - catching here and reporting via return value is routine
    // graceful degradation, not the "catch and say nothing" pattern
    // clang-tidy's bugprone-empty-catch flags.
    try {
        const auto it = std::find_if(m_globals.begin(), m_globals.end(),
                                     [name](const wayland_global &g) { return g.name == name; });
        if (it != m_globals.end()) {
            it->interface = std::move(interface);
            it->version = version;
            return true;
        }
        m_globals.push_back(wayland_global{name, std::move(interface), version});
        return true;
    } catch (const std::bad_alloc &) {
        return false;
    }
}

void global_catalog::remove(std::uint32_t name) noexcept {
    const auto it = std::find_if(m_globals.begin(), m_globals.end(),
                                 [name](const wayland_global &g) { return g.name == name; });
    if (it != m_globals.end()) {
        m_globals.erase(it);
    }
}

const wayland_global *global_catalog::find_by_interface(std::string_view interface) const noexcept {
    const auto it =
        std::find_if(m_globals.begin(), m_globals.end(),
                     [interface](const wayland_global &g) { return g.interface == interface; });
    return it != m_globals.end() ? &(*it) : nullptr;
}

const wayland_global *global_catalog::find_by_name(std::uint32_t name) const noexcept {
    const auto it = std::find_if(m_globals.begin(), m_globals.end(),
                                 [name](const wayland_global &g) { return g.name == name; });
    return it != m_globals.end() ? &(*it) : nullptr;
}

std::uint32_t global_catalog::clamp_version(std::uint32_t supported,
                                            std::uint32_t announced) noexcept {
    return supported < announced ? supported : announced;
}

} // namespace glintfx::platform
