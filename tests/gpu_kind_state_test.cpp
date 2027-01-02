// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <print>
#include <string>
#include <string_view>

#include <glintfx/platform/gl/gpu.hpp>

#include "platform/gl/gpu_kind_state.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gpu_kind_state_test.cpp - GL-CONTEXT (docs/plano-w6b-placa-e-laco.md
// fatia 2b, sec. 10.3, D-W6b-13, GODS_LAWS.md GL-20/GL-40): the TDD red/
// green witness for glintfx::platform::gpu_kind_state (src/platform/
// gl/gpu_kind_state.hpp) - the four cases the plan's own fatia 2b row
// names.
//
// RED, SEEN: before gpu_kind_state.hpp existed, this file's own
// #include line failed to compile.

using glintfx::gltfx_gpu_info;
using glintfx::gltfx_gpu_kind;
using glintfx::platform::gpu_kind_state;

GLINTFX_TEST(gpu_kind_state_is_born_unknown_with_an_empty_name) {
    const gpu_kind_state state;
    const gltfx_gpu_info info = state.read();
    GLINTFX_CHECK(info.kind == gltfx_gpu_kind::unknown);
    GLINTFX_CHECK(info.name.empty());
}

GLINTFX_TEST(gpu_kind_state_learns_software_from_what_the_adapter_tells_it) {
    gpu_kind_state state;
    state.learn(gltfx_gpu_kind::software, "llvmpipe");
    const gltfx_gpu_info info = state.read();
    GLINTFX_CHECK(info.kind == gltfx_gpu_kind::software);
    GLINTFX_CHECK(info.name == "llvmpipe");
}

GLINTFX_TEST(gpu_kind_state_never_invents_a_name_an_empty_one_stays_empty) {
    gpu_kind_state state;
    state.learn(gltfx_gpu_kind::dedicated, std::string_view{});
    const gltfx_gpu_info info = state.read();
    GLINTFX_CHECK(info.kind == gltfx_gpu_kind::dedicated);
    GLINTFX_CHECK(info.name.empty());
}

// GL-GPU-KIND (docs/plano-w6b-fatias-5.md sec. 4.1, D-W6b-33): learn()
// gained a third argument, enumeration_index - defaults to the
// sentinel so every OLDER two-argument call site above keeps reading
// back k_gltfx_gpu_index_unknown, and a caller that DOES pass a real
// index gets it back unchanged.
GLINTFX_TEST(gpu_kind_state_learn_without_index_reads_back_the_sentinel) {
    gpu_kind_state state;
    state.learn(gltfx_gpu_kind::dedicated, "NVIDIA GeForce RTX 3050 Laptop GPU");
    GLINTFX_CHECK_EQ(state.read().enumeration_index, glintfx::k_gltfx_gpu_index_unknown);
}

GLINTFX_TEST(gpu_kind_state_learn_with_index_reads_it_back_unchanged) {
    gpu_kind_state state;
    state.learn(gltfx_gpu_kind::dedicated, "NVIDIA GeForce RTX 3050 Laptop GPU", 1);
    GLINTFX_CHECK_EQ(state.read().enumeration_index, std::uint32_t{1});
}

// GPU-QUERY-OOM-NOME: the name is a COPY. GL_RENDERER is the driver's memory, with no lifetime the
// library can promise, so the state must not go on pointing at it.
GLINTFX_TEST(gpu_kind_state_keeps_its_own_copy_of_the_name) {
    constexpr std::string_view k_name = "Mesa Intel(R) UHD Graphics";
    std::array<char, 32> driver_memory{};
    k_name.copy(driver_memory.data(), k_name.size());

    gpu_kind_state state;
    state.learn(gltfx_gpu_kind::shared, std::string_view{driver_memory.data(), k_name.size()});
    driver_memory.fill('x');

    GLINTFX_CHECK(state.read().name == k_name);
}

// The copy holds at most 255 bytes, and the cut never splits a UTF-8 character.
GLINTFX_TEST(gpu_kind_state_cuts_a_300_byte_name_on_a_utf8_boundary) {
    // 254 'a', then U+00E9 (two bytes, at positions 254 and 255), then 'b' up to 300 bytes.
    std::string name(254, 'a');
    name += "\xC3\xA9";
    name.append(300 - name.size(), 'b');
    GLINTFX_CHECK_EQ(name.size(), std::size_t{300});

    gpu_kind_state state;
    state.learn(gltfx_gpu_kind::dedicated, name);
    // 255 bytes would keep half of the two byte character: the whole character is left out.
    GLINTFX_CHECK(state.read().name == std::string(254, 'a'));

    // With one byte characters the cut is at 255.
    state.learn(gltfx_gpu_kind::dedicated, std::string(300, 'c'));
    GLINTFX_CHECK(state.read().name == std::string(255, 'c'));
}

GLINTFX_TEST(gpu_kind_state_closed_four_value_enumeration) {
    const std::array<gltfx_gpu_kind, 4> kinds{
        gltfx_gpu_kind::unknown,
        gltfx_gpu_kind::software,
        gltfx_gpu_kind::shared,
        gltfx_gpu_kind::dedicated,
    };

    int analyzed = 0;
    for (const gltfx_gpu_kind kind : kinds) {
        gpu_kind_state state;
        state.learn(kind, "example");
        GLINTFX_CHECK(state.read().kind == kind);
        ++analyzed;
    }
    GLINTFX_CHECK_EQ(analyzed, static_cast<int>(kinds.size()));
    std::println("gpu_kind_state_closed_four_value_enumeration: {} kinds analyzed, {} found",
                 analyzed, kinds.size());
}
