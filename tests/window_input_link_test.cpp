// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstdint>

#include <glintfx/core/err.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/window/window_input_link.hpp"

// A stand-in for the system: the surface the input is attached to, and the roster the attach
// joins. The ends record whether the surface was alive when they were asked to detach.
namespace {

struct fake_system {
    bool surface_alive = true;
    bool attach_answer = true;
    int attached = 0;
    int detached = 0;
    int joined = 0;
    bool surface_alive_at_detach = false;
};

// Joins the roster, then refuses when the system has no memory: a refusal leaves nothing joined.
bool fake_attach(void *context) noexcept {
    auto *system = static_cast<fake_system *>(context);
    system->attached += 1;
    system->joined += 1;
    if (!system->attach_answer) {
        system->joined -= 1;
        return false;
    }
    return true;
}

void fake_detach(void *context) noexcept {
    auto *system = static_cast<fake_system *>(context);
    system->detached += 1;
    system->joined -= 1;
    system->surface_alive_at_detach = system->surface_alive;
}

glintfx::window_input_ends ends_of(fake_system &system) noexcept {
    glintfx::window_input_ends ends;
    ends.context = &system;
    ends.attach = &fake_attach;
    ends.detach = &fake_detach;
    return ends;
}

} // namespace

// The window leaves the input before its surface is destroyed: the link goes first.
GLINTFX_TEST(the_window_leaves_the_input_before_its_surface_dies) {
    fake_system system;
    {
        glintfx::window_input_link link;
        GLINTFX_CHECK(link.link(ends_of(system)).has_value());
        GLINTFX_CHECK(system.detached == 0);
    }
    GLINTFX_CHECK(system.detached == 1);
    GLINTFX_CHECK(system.surface_alive_at_detach);
    GLINTFX_CHECK(system.joined == 0);
}

// No memory for the input: the link answers out_of_memory, detaches nothing, and leaves nothing
// joined. The joined count is the fake's own bookkeeping; the real attach must undo its join the
// same way before it refuses (window_input_attachment, commit 4).
GLINTFX_TEST(a_window_whose_input_has_no_memory_refuses_with_out_of_memory) {
    fake_system system;
    system.attach_answer = false;
    {
        glintfx::window_input_link link;
        const glintfx::gltfx_rslt<void> result = link.link(ends_of(system));
        GLINTFX_CHECK(!result.has_value());
        GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::out_of_memory);
    }
    GLINTFX_CHECK(system.attached == 1);
    GLINTFX_CHECK(system.detached == 0);
    GLINTFX_CHECK(system.joined == 0);
}
