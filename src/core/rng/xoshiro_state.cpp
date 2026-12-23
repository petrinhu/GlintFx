// SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/rng/xoshiro_state.hpp"

namespace glintfx {

gltfx_xoshiro256ss xoshiro_state_from_words(std::uint64_t w0, std::uint64_t w1, std::uint64_t w2,
                                            std::uint64_t w3) noexcept {
    // D-RNG-4: the all-zero state is illegal for xoshiro256**; the last word is
    // forced to 1.
    if (w0 == 0u && w1 == 0u && w2 == 0u && w3 == 0u) {
        w3 = 1u;
    }
    return gltfx_xoshiro256ss{{w0, w1, w2, w3}};
}

} // namespace glintfx
