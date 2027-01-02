// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdlib>
#include <new>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include <EGL/egl.h>
#include <EGL/eglext.h>

#include <glintfx/core/err_code.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/egl_device_enumeration.hpp"
#include "platform/wayland/egl_device_query.hpp"

// egl_device_query_oom_test.cpp - GPU-QUERY-OOM-NOME: the EGL device query and the GPU enumeration
// under a refused allocation. Neither may end the consumer's process.
//
// FAKE eglGetProcAddress, AND WHY: the software device of the CI container has no device node, so
// the real EGL never reaches the lines that copy a path. This file defines its own
// eglGetProcAddress(), which hands out an eglQueryDeviceStringEXT that answers with 19 character
// paths (past the 15 characters a std::string keeps without allocating). The production .cpp files
// are compiled a second time into this executable, so their reference resolves to the definition
// below; each case counts the calls the fake received, so a run that reached the real EGL instead
// fails. The paths name nothing on disk: no real device is ever opened. No window, no compositor.

namespace {

constexpr std::string_view k_render_node = "/nonexistent/render";
constexpr std::string_view k_primary_node = "/nonexistent/card00";

const char *g_render_node = k_render_node.data();
bool g_offer_query_devices = true;
std::size_t g_device_string_calls = 0;

bool g_force_alloc_failure = false;
std::size_t g_calls_to_allow_before_failure = 0;
std::size_t g_override_new_call_count = 0;

[[nodiscard]] bool should_fail_this_allocation() noexcept {
    if (!g_force_alloc_failure) {
        return false;
    }
    if (g_calls_to_allow_before_failure > 0) {
        --g_calls_to_allow_before_failure;
        return false;
    }
    return true;
}

// Same declare-and-skip valve as drm_device_facts_oom_test.cpp: under AddressSanitizer this file's
// own operator new does not get to refuse anything, so an armed case would measure nothing.
[[nodiscard]] bool oom_forcing_declared_not_applicable() {
#if defined(__SANITIZE_ADDRESS__)
    return true;
#else
    return std::getenv("GLINTFX_OOM_TEST_FORCE_NOT_APPLICABLE") != nullptr;
#endif
}

void declare_oom_forcing_not_applicable(std::string_view case_name) {
    std::println(stderr,
                 "egl_device_query_oom_test: {} declared NOT APPLICABLE under AddressSanitizer",
                 case_name);
}

const char *EGLAPIENTRY fake_query_device_string(EGLDeviceEXT /*device*/, EGLint name) {
    ++g_device_string_calls;
    if (name == EGL_DRM_RENDER_NODE_FILE_EXT) {
        return g_render_node;
    }
    if (name == EGL_DRM_DEVICE_FILE_EXT) {
        return k_primary_node.data();
    }
    return "EGL_EXT_device_drm";
}

EGLBoolean EGLAPIENTRY fake_query_devices(EGLint max_devices, EGLDeviceEXT *devices,
                                          EGLint *num_devices) {
    static int only_device = 0;
    if (max_devices < 1) {
        return EGL_FALSE;
    }
    devices[0] = &only_device;
    *num_devices = 1;
    return EGL_TRUE;
}

} // namespace

extern "C" __eglMustCastToProperFunctionPointerType EGLAPIENTRY
eglGetProcAddress(const char *procname) {
    const std::string_view name = procname;
    if (name == "eglQueryDeviceStringEXT") {
        return reinterpret_cast<__eglMustCastToProperFunctionPointerType>(
            &fake_query_device_string);
    }
    if (name == "eglQueryDevicesEXT" && g_offer_query_devices) {
        return reinterpret_cast<__eglMustCastToProperFunctionPointerType>(&fake_query_devices);
    }
    return nullptr;
}

void *operator new(std::size_t size) {
    ++g_override_new_call_count;
    if (should_fail_this_allocation()) {
        throw std::bad_alloc();
    }
    if (void *p = std::malloc(size); p != nullptr) {
        return p;
    }
    throw std::bad_alloc();
}

void *operator new(std::size_t size, const std::nothrow_t & /*tag*/) noexcept {
    ++g_override_new_call_count;
    if (should_fail_this_allocation()) {
        return nullptr;
    }
    return std::malloc(size);
}

void operator delete(void *p) noexcept { std::free(p); }

void operator delete(void *p, std::size_t /*size*/) noexcept { std::free(p); }

void operator delete(void *p, const std::nothrow_t & /*tag*/) noexcept { std::free(p); }

// A path that does not fit the fixed space (64 bytes, terminator included) is absent, never cut: a
// cut path could name another node.
GLINTFX_TEST(egl_device_query_takes_a_path_that_does_not_fit_as_absent) {
    const std::string longest_that_fits(63, 'n');
    const std::string one_byte_too_long(64, 'n');
    int device = 0;

    g_render_node = longest_that_fits.c_str();
    const egl_device_facts fits = query_egl_device_facts(&device);
    g_render_node = one_byte_too_long.c_str();
    const egl_device_facts too_long = query_egl_device_facts(&device);
    g_render_node = k_render_node.data();

    GLINTFX_CHECK(std::string_view{fits.render_node.data()} == longest_that_fits);
    GLINTFX_CHECK(too_long.render_node.empty());
    GLINTFX_CHECK(std::string_view{too_long.primary_node.data()} == k_primary_node);
}

// GUARD, GREEN BEFORE THE FIX: with eglQueryDevicesEXT absent, the enumeration hands its error on
// after every allocation of that error is already done. Any further allocation is refused.
GLINTFX_TEST(egl_gpu_enumeration_hands_its_error_on_without_allocating) {
    if (oom_forcing_declared_not_applicable()) {
        declare_oom_forcing_not_applicable(
            "egl_gpu_enumeration_hands_its_error_on_without_allocating");
        return;
    }

    g_offer_query_devices = false;
    const std::size_t before = g_override_new_call_count;
    {
        const glintfx::gltfx_err same_error =
            glintfx::gltfx_err(glintfx::gltfx_err_code::unsupported)
                .with_rejected_value("egl_device_enumeration");
        GLINTFX_CHECK(!same_error.rejected_value().empty());
    }
    const std::size_t allocations_of_the_error = g_override_new_call_count - before;
    GLINTFX_CHECK(allocations_of_the_error > 0);
    std::println("egl_device_query_oom_test: the error takes {} allocation(s) to build",
                 allocations_of_the_error);

    std::vector<std::string> names;
    g_calls_to_allow_before_failure = allocations_of_the_error;
    g_force_alloc_failure = true;
    const auto listed = glintfx::platform::enumerate_gpus_egl(names);
    g_force_alloc_failure = false;
    g_offer_query_devices = true;

    GLINTFX_CHECK(listed.has_error());
    GLINTFX_CHECK(listed.err().code() == glintfx::gltfx_err_code::unsupported ||
                  listed.err().code() == glintfx::gltfx_err_code::out_of_memory);
}

// THE CASE: a 19 character path copied inside a noexcept function, with the very next allocation
// refused. The process goes on and the paths arrive whole.
GLINTFX_TEST(egl_device_query_survives_an_armed_allocator_with_whole_paths) {
    if (oom_forcing_declared_not_applicable()) {
        declare_oom_forcing_not_applicable(
            "egl_device_query_survives_an_armed_allocator_with_whole_paths");
        return;
    }

    int device = 0;
    g_device_string_calls = 0;
    g_calls_to_allow_before_failure = 0;
    g_force_alloc_failure = true;
    const egl_device_facts facts = query_egl_device_facts(&device);
    g_force_alloc_failure = false;

    GLINTFX_CHECK(g_device_string_calls > 0);
    std::println("egl_device_query_oom_test: {} device string(s) read from the fake",
                 g_device_string_calls);
    GLINTFX_CHECK(facts.queried);
    GLINTFX_CHECK(std::string_view{facts.render_node.data()} == k_render_node);
    GLINTFX_CHECK(std::string_view{facts.primary_node.data()} == k_primary_node);
}
