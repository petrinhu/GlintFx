// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// png_decode_kit.cpp - the generated fixture kit of the decode (tests/fixtures/png_decode/), made
// into one list for the tests (IMG-PNG, ordem 2.2 and decision D-WP1-0187). The kit's own file is
// included here once, so the thirteen decode tests and the sweep do not each compile 1.2 MB of
// bytes.

#include "harness/png_decode_kit.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "glintfx/image/png_decode.hpp"
#include "glintfx/image/png_info.hpp"

namespace glintfx::test_support {

#include "fixtures/png_decode/png_decode_fixtures.inc"

namespace {

// Every record of the generator, in its order. Generated from the kit; a record missing here is a
// fixture the tests never see.
const std::array<const png_decode_fixture *, 343> k_all = {
    {&dec_000, &dec_001, &dec_002, &dec_003, &dec_004, &dec_005, &dec_006, &dec_007, &dec_008,
     &dec_009, &dec_010, &dec_011, &dec_012, &dec_013, &dec_014, &dec_015, &dec_016, &dec_017,
     &dec_018, &dec_019, &dec_020, &dec_021, &dec_022, &dec_023, &dec_024, &dec_025, &dec_026,
     &dec_027, &dec_028, &dec_029, &dec_030, &dec_031, &dec_032, &dec_033, &dec_034, &dec_035,
     &dec_036, &dec_037, &dec_038, &dec_039, &dec_040, &dec_041, &dec_042, &dec_043, &dec_044,
     &dec_045, &dec_046, &dec_047, &dec_048, &dec_049, &dec_050, &dec_051, &dec_052, &dec_053,
     &dec_054, &dec_055, &dec_056, &dec_057, &dec_058, &dec_059, &dec_060, &dec_061, &dec_062,
     &dec_063, &dec_064, &dec_065, &dec_066, &dec_067, &dec_068, &dec_069, &dec_070, &dec_071,
     &dec_072, &dec_073, &dec_074, &dec_075, &dec_076, &dec_077, &dec_078, &dec_079, &dec_080,
     &dec_081, &dec_082, &dec_083, &dec_084, &dec_085, &dec_086, &dec_087, &dec_088, &dec_089,
     &dec_090, &dec_091, &dec_092, &dec_093, &dec_094, &dec_095, &dec_096, &dec_097, &dec_098,
     &dec_099, &dec_100, &dec_101, &dec_102, &dec_103, &dec_104, &dec_105, &dec_106, &dec_107,
     &dec_108, &dec_109, &dec_110, &dec_111, &dec_112, &dec_113, &dec_114, &dec_115, &dec_116,
     &dec_117, &dec_118, &dec_119, &dec_120, &dec_121, &dec_122, &dec_123, &dec_124, &dec_125,
     &dec_126, &dec_127, &dec_128, &dec_129, &dec_130, &dec_131, &dec_132, &dec_133, &dec_134,
     &dec_135, &dec_136, &dec_137, &dec_138, &dec_139, &dec_140, &dec_141, &dec_142, &dec_143,
     &dec_144, &dec_145, &dec_146, &dec_147, &dec_148, &dec_149, &dec_150, &dec_151, &dec_152,
     &dec_153, &dec_154, &dec_155, &dec_156, &dec_157, &dec_158, &dec_159, &dec_160, &dec_161,
     &dec_162, &dec_163, &dec_164, &dec_165, &dec_166, &dec_167, &dec_168, &dec_169, &dec_170,
     &dec_171, &dec_172, &dec_173, &dec_174, &dec_175, &dec_176, &dec_177, &dec_178, &dec_179,
     &dec_180, &dec_181, &dec_182, &dec_183, &dec_184, &dec_185, &dec_186, &dec_187, &dec_188,
     &dec_189, &dec_190, &dec_191, &dec_192, &dec_193, &dec_194, &dec_195, &dec_196, &dec_197,
     &dec_198, &dec_199, &dec_200, &dec_201, &dec_202, &dec_203, &dec_204, &dec_205, &dec_206,
     &dec_207, &dec_208, &dec_209, &dec_210, &dec_211, &dec_212, &dec_213, &dec_214, &dec_215,
     &dec_216, &dec_217, &dec_218, &dec_219, &dec_220, &dec_221, &dec_222, &dec_223, &dec_224,
     &dec_225, &dec_226, &dec_227, &dec_228, &dec_229, &dec_230, &dec_231, &dec_232, &dec_233,
     &dec_234, &dec_235, &dec_236, &dec_237, &dec_238, &dec_239, &dec_240, &dec_241, &dec_242,
     &dec_243, &dec_244, &dec_245, &dec_246, &dec_247, &dec_248, &dec_249, &dec_250, &dec_251,
     &dec_252, &dec_253, &dec_254, &dec_255, &dec_256, &dec_257, &dec_258, &dec_259, &dec_260,
     &dec_261, &dec_262, &dec_263, &dec_264, &dec_265, &dec_266, &dec_267, &dec_268, &dec_269,
     &dec_270, &dec_271, &dec_272, &dec_273, &dec_274, &dec_275, &dec_276, &dec_277, &dec_278,
     &dec_279, &dec_280, &dec_281, &dec_282, &dec_283, &dec_284, &dec_285, &dec_286, &dec_287,
     &dec_288, &dec_289, &dec_290, &dec_291, &dec_292, &dec_293, &dec_294, &dec_295, &dec_296,
     &dec_297, &dec_298, &dec_299, &dec_300, &dec_301, &dec_302, &dec_303, &dec_304, &dec_305,
     &dec_306, &dec_307, &dec_308, &dec_309, &dec_310, &dec_311, &dec_312, &dec_313, &dec_314,
     &dec_315, &dec_316, &dec_317, &dec_318, &dec_319, &dec_320, &dec_321, &dec_322, &dec_323,
     &dec_324, &dec_325, &dec_326, &dec_327, &dec_328, &dec_329, &dec_330, &dec_331, &dec_332,
     &dec_333, &dec_334, &dec_335, &dec_336, &dec_337, &dec_338, &dec_339, &dec_340, &dec_341,
     &dec_342}};

} // namespace

std::span<const png_decode_fixture *const> decode_kit_all() noexcept {
    return std::span<const png_decode_fixture *const>(k_all.data(), k_all.size());
}

} // namespace glintfx::test_support
