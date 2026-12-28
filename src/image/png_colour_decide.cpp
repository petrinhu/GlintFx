// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_colour_decide.hpp"

namespace glintfx::image::detail {
namespace {

constexpr std::uint8_t k_none = 0;
constexpr std::uint8_t k_cicp = 1;
constexpr std::uint8_t k_iccp = 2;
constexpr std::uint8_t k_srgb = 3;
constexpr std::uint8_t k_chrm_gama = 4;

constexpr std::uint8_t k_assumed = 0;
constexpr std::uint8_t k_declared = 1;
constexpr std::uint8_t k_linear = 2;
constexpr std::uint8_t k_other = 3;

constexpr std::uint8_t k_transfer_linear = 8;
constexpr std::uint8_t k_srgb_primaries = 1;
constexpr std::uint8_t k_srgb_transfer = 13;
constexpr std::uint32_t k_linear_gamma = 100000U;

// cICP with the sRGB code points of ITU-T H.273 is declared sRGB; with a linear transfer it is
// linear.
png_colour_decision decide_cicp(const png_cicp_data &cicp) noexcept {
    if (cicp.transfer_function == k_transfer_linear) {
        return {k_cicp, k_linear};
    }
    const bool srgb = cicp.color_primaries == k_srgb_primaries &&
                      cicp.transfer_function == k_srgb_transfer && cicp.matrix_coefficients == 0 &&
                      cicp.video_full_range_flag == 1;
    return {k_cicp, srgb ? k_declared : k_other};
}

// cHRM and gAMA share priority 4; they are linear only together, with gAMA of 100000 (PNG 3
// section 11.3.2).
png_colour_decision decide_chrm_gama(const png_colour_fields &colour) noexcept {
    const bool linear = colour.has_chrm && colour.has_gama && colour.gamma == k_linear_gamma;
    return {k_chrm_gama, linear ? k_linear : k_other};
}

} // namespace

png_colour_decision png_decide_colour(const png_colour_fields &colour) noexcept {
    if (colour.has_cicp) {
        return decide_cicp(colour.cicp);
    }
    if (colour.has_iccp) {
        return {k_iccp, k_other};
    }
    if (colour.has_srgb) {
        return {k_srgb, k_declared};
    }
    if (colour.has_chrm || colour.has_gama) {
        return decide_chrm_gama(colour);
    }
    return {k_none, k_assumed};
}

} // namespace glintfx::image::detail
