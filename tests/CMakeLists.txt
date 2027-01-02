# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# tests/CMakeLists.txt
#
# Single subject: the glintfx test suite, its own harness and the
# cases that link against it. tests/package/ is a standalone,
# purpose-built CMake project (proves find_package outside the tree);
# it does NOT enter here, by design.

add_library(glintfx_test_harness STATIC
    harness/test_registry.cpp
    harness/check.cpp
    harness/harness_main.cpp
)
target_include_directories(glintfx_test_harness PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
glintfx_apply_compile_options(glintfx_test_harness)

glintfx_add_test(version_test)
# WIN32-MOUSE-WHEEL-FLAKE: the rule of the Windows mouse diagnostic, proved on every system.
glintfx_add_test(mouse_move_verdict_test)
glintfx_add_test(fill_polygon_types_test)
glintfx_add_test(err_code_test)
glintfx_add_test(err_no_alloc_test)
glintfx_add_test(err_context_test)

# ERR-COPY-RED, T1 (TODO.md, ESCOPO.md Decisao 17, GODS_LAWS.md
# GL-20/L-35): vermelho de COMPILACAO - o static_assert do proprio
# arquivo reprova o build, nao uma asserção em runtime. Ver o header
# comment do arquivo para a razao exata.
glintfx_add_test(err_copy_is_nothrow_static_assert_test)

# ERR-COPY-FIX, T4/T5 (TODO.md, ESCOPO.md Decisao 17, GODS_LAWS.md
# GL-20/GL-35 do projeto): guardas de regressao da semantica nova
# (contexto compartilhado + copia-na-escrita) - ver o header comment
# do arquivo para a razao de nao serem TDD.
glintfx_add_test(err_copy_on_write_test)
glintfx_add_test(rslt_test)
glintfx_add_test(err_format_test)

# QA gate fix, 27/08/2026 (GODS_LAWS.md GL-20/GL-40): proves
# glintfx::test::ensure_check_failure_was_recorded() (harness/check.hpp),
# the invariant check harness_main.cpp's catch (const case_check_failed &)
# clause now calls instead of the empty body clang-tidy's
# bugprone-empty-catch reproved - see the test file's own header comment.
glintfx_add_test(harness_check_invariant_test)

# HARNESS-ZERO-CASOS (GODS_LAWS.md GL-40, CTO finding of 30/09/2026): an executable with ZERO
# registered cases must REPROVE, never pass silently, and for the RIGHT reason. The fixture registers
# no GLINTFX_TEST on purpose. WILL_FAIL is NOT used: it accepts any non-zero exit (a crash, an exit(2),
# a reworded refusal). tests/tools/harness_zero_cases_reproves.cmake requires rc == 1 exactly and the
# refusal line (spelled out in that script) exactly once. See the fixture's header comment.
add_executable(harness_zero_cases_fixture harness_zero_cases_fixture.cpp)
target_link_libraries(harness_zero_cases_fixture PRIVATE glintfx_test_harness)
glintfx_apply_compile_options(harness_zero_cases_fixture)
add_test(
    NAME harness_zero_cases_reproves_test
    COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:harness_zero_cases_fixture>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/harness_zero_cases_reproves.cmake"
)
set_tests_properties(harness_zero_cases_reproves_test PROPERTIES LABELS unit)

# CORE-COLOR (TODO.md, GODS_LAWS.md GL-19/GL-26): frozen layout of
# gltfx_rgba plus the round-trip/premultiply conversions - see
# color_test.cpp's own header comment.
glintfx_add_test(color_test)

# R2D-SHAPES, S1 (docs/auditoria-api-shapes.md section 2; GODS_LAWS.md GL-19/GL-20/GL-26): frozen
# layout of the public formas-2D types - the vertex of fill_triangles() (vertex_2d_layout_test)
# and the ellipse of core/ellipse.hpp (ellipse_test). See each file's own header comment.
glintfx_add_test(vertex_2d_layout_test)
# W8 deep verification C4-1 (D-W8-2008): the resolver packets never change shape (D-W8-1247); the
# static_asserts of image_resolver_layout_test.cpp stop the build if a field is added or retyped.
glintfx_add_test(image_resolver_layout_test)
# N1 of the nine-patch frame (R2D-NINEPATCH): the frozen layout of the public value types of
# draw2d/nine_patch.hpp. See the static_asserts of nine_patch_layout_test.cpp.
glintfx_add_test(nine_patch_layout_test)
# R2D-CLIP-SHAPE F4: the frozen layout of the public value types of push_clip_shape(), in
# draw2d/clip_shape.hpp. See the static_asserts of clip_shape_layout_test.cpp.
glintfx_add_test(clip_shape_layout_test)
# N2 of the nine-patch frame (R2D-NINEPATCH): the pure geometry of the nine parts, the shared edges
# and the fit of the widths (src/draw2d/nine_patch_geometry.cpp). See nine_patch_geometry_test.cpp.
glintfx_add_test(nine_patch_geometry_test)
target_include_directories(nine_patch_geometry_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(nine_patch_geometry_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_geometry.cpp"
)
# N3 of the nine-patch frame (R2D-NINEPATCH): the tile of one axis for the four modes and the
# tile count of the frame (src/draw2d/nine_patch_tiles.cpp). See nine_patch_tiles_test.cpp.
glintfx_add_test(nine_patch_tiles_test)
target_include_directories(nine_patch_tiles_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(nine_patch_tiles_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_tiles.cpp"
)
# N4 of the nine-patch frame (R2D-NINEPATCH): the pure check of one draw call, in the order of
# the reasons (src/draw2d/nine_patch_check.cpp). See nine_patch_check_test.cpp.
glintfx_add_test(nine_patch_check_test)
target_include_directories(nine_patch_check_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(nine_patch_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_tiles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_check.cpp"
)
glintfx_add_test(ellipse_test)

# IMG-MODULES (TODO.md, GODS_LAWS.md GL-20): the format constants of the two
# internal pure layers, src/compression (RFC 1951 / RFC 1950) and src/image
# (PNG 3). See each test file's own header comment. Both need the same
# PRIVATE "${PROJECT_SOURCE_DIR}/src" include dir as the internal headers above.
glintfx_add_test(compression_format_test)
target_include_directories(compression_format_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
glintfx_add_test(image_format_test)
target_include_directories(image_format_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# R2D-SPRITE-SHADE, H1 (docs/auditoria-api-sprite-shade.md, section 2): the projection of an upright
# piece's shadow, directional and point - see projected_shadow_test.cpp's own header comment.
glintfx_add_test(projected_shadow_test)

# R2D-SPRITE-SHADE, H4 (docs/auditoria-api-sprite-shade.md, section 2.1): the light that point lights
# put on ground vertices, a pure function of the core - see light_tint_test.cpp's own header comment.
glintfx_add_test(light_tint_test)

# R2D-TEXTURE (core/atlas_allocator.hpp): the atlas allocator through its public API
# (atlas_allocator_test), and its interior and two of its atoms alone, each recompiled straight
# into its own test - none has a GLINTFX_API symbol, so an armed memory reaches every request on
# every system, Windows/SHARED included, with no DLL hook (the loop_open_alloc_failure_test
# technique). See each file's own header comment.
glintfx_add_test(atlas_allocator_test)
glintfx_add_test(atlas_geometry_test)
target_include_directories(atlas_geometry_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(atlas_geometry_test PRIVATE "${PROJECT_SOURCE_DIR}/src/core/atlas_geometry.cpp")
glintfx_add_test(atlas_slots_test)
target_include_directories(atlas_slots_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(atlas_slots_test PRIVATE "${PROJECT_SOURCE_DIR}/src/core/atlas_slots.cpp")
glintfx_add_test(atlas_allocator_impl_test)
target_include_directories(atlas_allocator_impl_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(atlas_allocator_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/core/atlas_allocator_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_slots.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_request_check.cpp"
)

# R2D-SHAPES, S1-fix1 (review N1 of S1, achado A1): the public defaults and the enumerator values of
# draw2d/stroke.hpp, each as the parecer fixes them - see stroke_test.cpp's own header comment.
glintfx_add_test(stroke_test)

# CORE-TIME (TODO.md W3, GODS_LAWS.md GL-19/GL-20/GL-26): the core
# layer's public representation of elapsed time - gltfx_duration/
# gltfx_time_point and the four gltfx_duration_*/gltfx_now() functions
# (gltfx_now() added by LOOP-RUN fatia 6a, D-W6b-52) - see
# time_test.cpp's own header comment.
glintfx_add_test(time_test)

# CORE-FIXED-STEP (LOOP-RUN fatia 6a, docs/plano-w6b-fatias-6-8.md
# D-W6b-47, GODS_LAWS.md GL-19/GL-20/GL-40): the optional passo-fixo atom
# a consumer reaches for on top of the raw, variable gltfx_frame_tick::
# elapsed - see fixed_step_test.cpp's own header comment. gltfx_fixed_
# step_accumulate() is public API (GLINTFX_API, exported from
# glintfx_library), so this needs no extra include dir/target_sources,
# exactly like time_test/math2d_test above.
glintfx_add_test(fixed_step_test)

# CORE-LOG CL-1 (TODO.md W5, GODS_LAWS.md GL-19/GL-20/GL-26/GL-40): the
# numeric, append-only severity scale plano/core-log.md Q2 fixes - see
# log_severity_test.cpp's own header comment.
glintfx_add_test(log_severity_test)

# CORE-LOG CL-2 (TODO.md W5, GODS_LAWS.md GL-19/GL-20/GL-26/GL-40): the
# tagged, non-allocating value/field types plano/core-log.md Q3
# fixes - see log_field_test.cpp's own header comment. The two macros
# hand the test the REAL committed header paths, so its own "no
# std::variant/std::string in the header" check greps the actual
# source, not a copy.
glintfx_add_test(log_field_test)
target_compile_definitions(log_field_test PRIVATE
    "GLTFX_LOG_VALUE_HEADER_SOURCE=\"${PROJECT_SOURCE_DIR}/include/glintfx/core/log/value.hpp\""
    "GLTFX_LOG_FIELD_HEADER_SOURCE=\"${PROJECT_SOURCE_DIR}/include/glintfx/core/log/field.hpp\""
)

# CORE-LOG CL-3 (TODO.md W5, GODS_LAWS.md GL-19/GL-20/GL-26/GL-40): the
# semi-opaque event envelope plano/core-log.md Q3/D-LOG-4 fixes - see
# log_event_test.cpp's own header comment. Needs src/core/log/
# event_data.hpp, a PRIVATE header (GODS_LAWS.md GL-19: "o header nasce
# interno") - the SAME "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir
# gfss_tokenizer_test/gfss_color_parse_test already add for their own
# private headers, above in this file.
glintfx_add_test(log_event_test)
target_include_directories(log_event_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# CORE-LOG CL-4 (TODO.md W5, GODS_LAWS.md GL-19/GL-20/GL-26/GL-40): sink
# registration and delivery, plano/core-log.md Q1/Q5/D-LOG-1/D-LOG-5 -
# see log_sink_test.cpp's own header comment. Needs src/core/log/
# emit.hpp, a PRIVATE header (GODS_LAWS.md GL-19) declaring the
# GLINTFX_API-exported (but not publicly documented) log_emit() this
# test calls directly against the SAME already-linked registry
# gltfx_log_set_sink/get_sink (public, sink.hpp) manipulate.
glintfx_add_test(log_sink_test)
target_include_directories(log_sink_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# CORE-LOG CL-5 (TODO.md W5, GODS_LAWS.md GL-19/GL-20/GL-26/GL-40): the
# hot-path cost promise, plano/core-log.md Q4 - see
# log_no_alloc_test.cpp's own header comment (harness of
# err_no_alloc_test.cpp/CE-2).
glintfx_add_test(log_no_alloc_test)
target_include_directories(log_no_alloc_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# CORE-LOG CL-6 (TODO.md W5, GODS_LAWS.md GL-19/GL-20/GL-26/GL-40):
# concurrency promise, plano/core-log.md Q5/D-LOG-5 - see
# log_sink_concurrency_test.cpp's own header comment (downgrade
# declared: ASan/UBSan, not TSan).
#
# NO find_package(Threads)/Threads::Threads (GODS_LAWS.md GL-07,
# dependencia zero - the CI gate check_dep_zero.py refused it):
# measured live (this machine, GCC 16.2.1/glibc 2.43 - forced relink,
# `ldd` shows no separate libpthread) that std::thread from the C++23
# standard library alone, without ANY extra find_package or link flag,
# compiles, links and runs a real joined thread. The reason: glibc
# 2.34+ (August 2021) merged pthread's symbols into libc itself, so
# there is no separate libpthread.so left to opt into - find_package
# (Threads) only exists to paper over platforms where pthread needs an
# EXTRA link flag, which is not this one.
#
# FLOOR CHECKED AGAINST ALL FIVE CI TARGETS, not just this machine
# (GODS_LAWS.md feedback_portao_congela_ambiente - a number/form
# measured on the author's own machine is not evidence for every
# other one): Fedora :latest is THIS machine's own Fedora 44 (glibc
# 2.43, CLAUDE.md's own documented pin); Ubuntu :latest is Ubuntu
# 26.04 per .github/workflows/ci.yml's own live-measured comment
# (27/08/2026), and even the OLDEST Ubuntu LTS still glibc-relevant
# (24.04) already ships 2.39 (ubuntu.pkgs.org, glibc-doc_2.39-...);
# Arch and CachyOS are rolling releases, always at or past whatever
# Fedora/Ubuntu ship; Windows has no glibc/pthread dependency at all
# (std::thread is native there). All five clear 2.34. If a target
# with an OLDER glibc (or a non-glibc libc without the merge, e.g. an
# old musl-based image) ever enters this matrix, THIS LINK BREAKS -
# that is the signal to add find_package(Threads) back, scoped to
# this one test, not to guess it away silently.
glintfx_add_test(log_sink_concurrency_test)
target_include_directories(log_sink_concurrency_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# CORE-LOG CL-7 (TODO.md W5, GODS_LAWS.md GL-04/GL-17/GL-19/GL-20/GL-26/
# GL-40): resolve_gpu_kind_report()/report_gpu_kind_resolved(), the
# platform-agnostic atom plano/core-log.md Q6.2/D-LOG-8 - see
# gpu_kind_report_test.cpp's own header comment. Needs src/platform/
# gl/gpu_kind_report.hpp, a PRIVATE header (GODS_LAWS.md GL-19) - same
# "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir gpu_kind_seam_test
# already adds below for its own sibling private header.
glintfx_add_test(gpu_kind_report_test)
target_include_directories(gpu_kind_report_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# resolve_gpu_kind_report() (gpu_kind_report.cpp) has no GLINTFX_API -
# deliberately (GODS_LAWS.md GL-19: internal, not part of the frozen
# public ABI) - so this test recompiles it, and the two seam functions
# it calls, a SECOND time into its own object set, the SAME technique
# gpu_kind_seam_test below already uses for those same two functions.
target_sources(gpu_kind_report_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_report.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_seam.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
)

# CORE-MATH2D (TODO.md W4, GODS_LAWS.md GL-19/GL-20/GL-26/GL-40): the six
# frozen pieces of the core layer's 2D math - vector, matrix,
# rectangle, transform, angle and interpolation - across the project's
# two precision families (double in the world, single on the screen).
# See math2d_test.cpp's own header comment for the map from each of the
# leader's four decisions to the case that proves it. No if(UNIX)
# guard: everything here is pure core-layer value types and standard
# library, so it registers unconditionally on all five platforms,
# exactly like version_test.
glintfx_add_test(math2d_test)

# ANIM-EASING (TODO.md; docs/reviews/auditoria-api-easing.md): the easing curves of core/easing.hpp, their
# references and tolerances, and the closed enumeration (GL-40). No if(UNIX) guard: pure core.
glintfx_add_test(easing_test)
# The R4 check builds an unknown kind through the internal door core/easing_access.hpp (src/).
target_include_directories(easing_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# RNG-PCG32 (TODO.md W9-D, GL-19/GL-20/GL-40): PCG-XSH-RR 64/32 of core/rng.hpp - the published
# round-one vector, the stream and copy invariants, and the frozen layout - see rng_test.cpp's
# own header comment. No if(UNIX) guard: pure core.
glintfx_add_test(rng_test)
# A rejection loop that never ends must fail this test, not hold the suite (RNG-DIST).
set_tests_properties(rng_test PROPERTIES TIMEOUT 30)

# RNG-DIST-COMPLETE: every distribution on both generators, the integer between two values, the
# shuffle and the index by weights, against the vectors of an independent oracle. No if(UNIX)
# guard: pure core.
glintfx_add_test(rng_cross_generator_test)
set_tests_properties(rng_cross_generator_test PROPERTIES TIMEOUT 30)
glintfx_add_test(rng_between_test)
set_tests_properties(rng_between_test PROPERTIES TIMEOUT 30)
glintfx_add_test(rng_shuffle_test)
set_tests_properties(rng_shuffle_test PROPERTIES TIMEOUT 30)
glintfx_add_test(rng_weighted_index_test)
set_tests_properties(rng_weighted_index_test PROPERTIES TIMEOUT 30)

# RNG-XOSHIRO and RNG-DIST (TODO.md W9-D, GL-19/GL-40): the atoms of the generators (namespace
# detail) - the all-zero guard (D-RNG-4), the high half of a 64x64 product (D-RNG-3) and the unit
# floats from bits (D-RNG-5) - tested directly. No if(UNIX) guard.
glintfx_add_test(rng_atoms_test)

# rng_standalone_test - RNG-SO-CABECALHO (TODO.md W9-D, GL-20/GL-40): the whole generator is in the
# headers, so a program includes core/rng.hpp and runs WITHOUT linking the framework. No
# target_link_libraries and only include/ on the path (no generated export.hpp), so any exported
# function breaks the build of this target. No harness, which links the library. No if(UNIX) guard.
add_executable(rng_standalone_test "${CMAKE_CURRENT_SOURCE_DIR}/rng_standalone_test.cpp")
target_include_directories(rng_standalone_test PRIVATE "${PROJECT_SOURCE_DIR}/include")
glintfx_apply_compile_options(rng_standalone_test)
add_test(NAME rng_standalone_test COMMAND rng_standalone_test)
set_tests_properties(rng_standalone_test PROPERTIES LABELS unit TIMEOUT 30)

# rng_minmax_macro_test - the generator headers must survive the min and max macros of <windows.h>
# without NOMINMAX (docs/api-conventions.md R6). Header-only, like rng_standalone_test. Other
# systems define the same two macros themselves, so no if(UNIX) guard.
add_executable(rng_minmax_macro_test "${CMAKE_CURRENT_SOURCE_DIR}/rng_minmax_macro_test.cpp")
target_include_directories(rng_minmax_macro_test PRIVATE "${PROJECT_SOURCE_DIR}/include")
glintfx_apply_compile_options(rng_minmax_macro_test)
add_test(NAME rng_minmax_macro_test COMMAND rng_minmax_macro_test)
set_tests_properties(rng_minmax_macro_test PROPERTIES LABELS unit TIMEOUT 30)

# RNG-COMPILED-FN (TODO.md W9-D, GL-20/GL-40): the generator functions are compiled into
# glintfx_library (GLINTFX_API), and the headers keep their header-only copies under the inline
# namespace rng_header_only. rng_exports_test calls every public function through the library
# with literal values. rng_mode_mix_test links one header-only object next to the library: the two
# modes give the same numbers and the same state, with no collision in the linker.
add_executable(rng_exports_test "${CMAKE_CURRENT_SOURCE_DIR}/rng_exports_test.cpp")
target_link_libraries(rng_exports_test PRIVATE glintfx::glintfx)
glintfx_apply_compile_options(rng_exports_test)
glintfx_copy_runtime_dlls_after_build(rng_exports_test)
add_test(NAME rng_exports_test COMMAND rng_exports_test)
set_tests_properties(rng_exports_test PROPERTIES LABELS unit TIMEOUT 30)

add_library(rng_mode_header_only_obj OBJECT "${CMAKE_CURRENT_SOURCE_DIR}/rng_mode_header_only.cpp")
target_include_directories(rng_mode_header_only_obj PRIVATE "${PROJECT_SOURCE_DIR}/include")
glintfx_apply_compile_options(rng_mode_header_only_obj)

add_executable(rng_mode_mix_test "${CMAKE_CURRENT_SOURCE_DIR}/rng_mode_mix_test.cpp"
               $<TARGET_OBJECTS:rng_mode_header_only_obj>)
target_link_libraries(rng_mode_mix_test PRIVATE glintfx::glintfx)
glintfx_apply_compile_options(rng_mode_mix_test)
glintfx_copy_runtime_dlls_after_build(rng_mode_mix_test)
add_test(NAME rng_mode_mix_test COMMAND rng_mode_mix_test)
set_tests_properties(rng_mode_mix_test PROPERTIES LABELS unit TIMEOUT 30)

# RNG-COMPILED-FN: the header-only symbol gate's subject. Only the header-only object and a main
# that takes the address of every copy; no library, so any compiled name it defines is a leak.
add_executable(rng_header_only_exe "${CMAKE_CURRENT_SOURCE_DIR}/rng_mode_header_only_main.cpp"
               $<TARGET_OBJECTS:rng_mode_header_only_obj>)
target_include_directories(rng_header_only_exe PRIVATE "${PROJECT_SOURCE_DIR}/include")
glintfx_apply_compile_options(rng_header_only_exe)

# The symbol gate: nm reads the ELF and archive tables, so it runs on the POSIX targets here;
# the Windows twin reads the same objects with dumpbin /symbols (rng_mode_symbols_win_test, below).

# ASSET-LOAD (TODO.md W3, GODS_LAWS.md GL-19/GL-20/GL-22/GL-40, ESCOPO.md
# SS2 decisions 4 and 8): path-to-bytes loader - see
# include/glintfx/platform/asset/file.hpp's own header comment (moved
# there from include/glintfx/asset/ by the lider's own ruling,
# 28/08/2026 adversarial review - see that header's "UNDER
# include/glintfx/platform/" paragraph) and asset_load_test.cpp's own
# header comment for the closed six-scenario matrix. No if(UNIX) guard:
# std::filesystem/std::ifstream are standard-library, not OS-specific,
# so this registers on every platform in the matrix, unconditionally,
# exactly like version_test above.
glintfx_add_test(asset_load_test)

# ASSET-FILE-TETO (TODO.md, revisao 0 T-10): the declared size ceiling of gltfx_load_file_bytes(),
# enforced while the file is read. See asset_file_ceiling_test.cpp's own header comment.
glintfx_add_test(asset_file_ceiling_test)

# ASSET-FILE-TETO review (23/12/2026): paths refused before a read - Windows device namespace
# (classified on every system) and POSIX character devices and FIFOs. See the file's own header.
glintfx_add_test(asset_file_refusal_test)

# FILE-UTF8 (TODO.md, GODS_LAWS.md GL-04/GL-20): os_error_code() of a failed read is the system's
# own code, on every system. See the file's own header comment.
glintfx_add_test(asset_file_os_code_test)

# FILE-UTF8 (TODO.md, GODS_LAWS.md GL-04/GL-20): a path longer than 260 characters reads the same
# bytes as a short one. One CTest entry per case, so each case's result and each declared skip is
# counted on its own (GL-40). The cases whose precondition a runner may lack (the UNC share and
# the long current directory) match their DOWNGRADE line as a skip; every other case has no skip
# pattern, so a failure there is a failure. See the file's own header comment.
glintfx_add_test_executable(asset_long_path_test)
foreach(long_path_case IN ITEMS
    path_longer_than_260_chars_reads_exact_bytes
    relative_path_longer_than_260_chars_reads_exact_bytes
    long_path_with_slashes_dot_and_dotdot_reads_exact_bytes
    accented_long_path_reads_exact_bytes
    unc_long_path_reads_exact_bytes
    missing_long_path_is_not_found
    directory_long_path_is_invalid_argument
    verbatim_exact_prefix_long_path_is_read_on_windows_only
    forward_slash_verbatim_spelling_is_invalid_argument
    device_namespace_spellings_are_refused_before_open
    path_over_32767_units_fails_without_abort
    legacy_device_name_nul_outcome_is_pinned
    device_name_with_extension_file_reads_exact_bytes
    trailing_dot_reads_like_name_without_dot)
    add_test(NAME asset_long_path_${long_path_case} COMMAND asset_long_path_test ${long_path_case})
    set_tests_properties(asset_long_path_${long_path_case} PROPERTIES LABELS unit)
endforeach()
set_tests_properties(asset_long_path_unc_long_path_reads_exact_bytes
    PROPERTIES SKIP_REGULAR_EXPRESSION "DOWNGRADE unc_long_path_reads_exact_bytes:")
# The long current directory case is its own executable, from the same source: on Windows it carries
# the longPathAware manifest, which the other cases must not have (with it the system accepts a long
# path without the loader's prefix, and they would prove nothing). Where the CI sets
# GLINTFX_REQUIRE_LONG_CWD (tools/ci/windows/prep.ps1, which enables long paths), a refusal to enter
# the long directory fails the case; elsewhere it stays a declared skip.
add_executable(asset_long_path_cwd_test "${CMAKE_CURRENT_SOURCE_DIR}/asset_long_path_test.cpp")
target_link_libraries(asset_long_path_cwd_test PRIVATE glintfx::glintfx glintfx_test_harness)
glintfx_apply_compile_options(asset_long_path_cwd_test)
glintfx_copy_runtime_dlls_after_build(asset_long_path_cwd_test)
if(MSVC)
    target_sources(asset_long_path_cwd_test PRIVATE asset_long_path_cwd.manifest)
endif()
if(DEFINED ENV{GLINTFX_REQUIRE_LONG_CWD})
    target_compile_definitions(asset_long_path_cwd_test PRIVATE GLINTFX_REQUIRE_LONG_CWD)
endif()
add_test(NAME asset_long_path_long_cwd_relative_path_reads_exact_bytes
    COMMAND asset_long_path_cwd_test long_cwd_relative_path_reads_exact_bytes)
set_tests_properties(asset_long_path_long_cwd_relative_path_reads_exact_bytes
    PROPERTIES LABELS unit
    SKIP_REGULAR_EXPRESSION "DOWNGRADE long_cwd_relative_path_reads_exact_bytes:")

# GFSS-TOKEN (TODO.md, GODS_LAWS.md GL-19/GL-20/GL-28): the gfss tokenizer's
# closed token-class vocabulary and its two value types - see
# gfss_token_test.cpp's own header comment.
glintfx_add_test(gfss_token_test)

# GFSS-TOKEN: the CSS-core scanning algorithm itself, on top of the
# types above - see gfss_tokenizer_test.cpp's own header comment.
#
# GODS_LAWS.md GL-40 achado 2 of 26/08/2026 ("a guarda de progresso so
# protege em depuracao"): this test also needs
# src/gfss/token_progress_guard.hpp, a PRIVATE header, to exercise the
# zero-progress guard's own predicate directly - the SAME
# "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir
# gl_proc_address_assign_test.cpp already adds for render/
# gl_proc_address.hpp above, added here on top of the target
# glintfx_add_test() just created (the same pattern wl_proto_link_test
# uses right below, calling a second setup function on an
# already-created test target).
glintfx_add_test(gfss_tokenizer_test)
target_include_directories(gfss_tokenizer_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# GFSS-COLOR-PARSE (TODO.md, GODS_LAWS.md GL-19/GL-20/GL-28/GL-40): hex/
# rgb()/rgba()/hsl()/hsla()/named-keyword color parsing built on top of
# GFSS-TOKEN's own token stream - see gfss_color_parse_test.cpp's own
# header comment. Needs src/gfss/color_parse.hpp and src/gfss/
# named_colors.hpp, both PRIVATE headers not yet promoted to
# include/glintfx/ (GODS_LAWS.md GL-19: "o header nasce interno") - the
# SAME "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir gfss_tokenizer_test
# above already adds for its own private headers.
glintfx_add_test(gfss_color_parse_test)
target_include_directories(gfss_color_parse_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# color_parse.cpp/named_colors.cpp define glintfx::style::detail::
# parse_color()/named_color_count()/named_color_at()/
# lookup_named_color() with NO GLINTFX_API - deliberately (GODS_LAWS.md
# GL-19: not yet a public, ABI-frozen symbol), which means glintfx_library
# (a SHARED library, hidden default visibility) never puts them in its
# dynamic symbol table. This test needs to call them DIRECTLY, so it
# compiles the SAME two .cpp files a SECOND time, straight into its own
# object set - the identical technique wl_proto_link_test above already
# uses for the generated Wayland protocol binding (see that test's own
# comment for why "compile it again into this executable" is correct
# here and not an ODR risk: two SEPARATE link units, the .so's hidden
# copy is never visible to the executable's linker pass at all).
target_sources(gfss_color_parse_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/color_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/oklab.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/named_colors.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/numeric_lexeme.cpp"
)

# GFSS-SEL-PARSE-CORE (TODO.md, GODS_LAWS.md GL-19/GL-20/GL-28/GL-40):
# selector grammar core (tag/.class/#id/*, compound, the four
# combinators, comma-separated list, every argument-less pseudo-class
# and the five functional ones recognized by name with a raw argument)
# built on top of GFSS-TOKEN's own token stream - see gfss_selector_
# parse_test.cpp's own header comment. Needs src/gfss/selector_parse.hpp
# and its own private siblings (selector_ast.hpp, selector_pseudo_
# vocabulary.hpp), none promoted to include/glintfx/ (GODS_LAWS.md GL-19:
# "o header nasce interno") - the SAME "${PROJECT_SOURCE_DIR}/src"
# PRIVATE include dir gfss_tokenizer_test/gfss_color_parse_test above
# already add for their own private headers. Diagnostics this parser
# produces live in the SAME shared src/gfss/diagnostic_vocabulary.hpp
# GFSS-TOKEN's own tokenizer already uses (project leader's decision,
# 27/08/2026: one list for the whole gfss track, not a separate one per
# producer layer - see diagnostic_vocabulary.hpp's own header comment),
# so no third vocabulary header is registered here.
glintfx_add_test(gfss_selector_parse_test)
target_include_directories(gfss_selector_parse_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# GFSS-IDENT-ESCAPE-DECODE (D-WP1-0122): the decoder's own table and its
# boundary proof against the real tokenizer. The decoder is compiled
# straight in, like selector_parse.cpp, because it carries no GLINTFX_API.
glintfx_add_test(gfss_escape_decode_test)
target_include_directories(gfss_escape_decode_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_escape_decode_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp")

# selector_parse.cpp defines glintfx::style::detail::parse_selector_list()
# with NO GLINTFX_API - deliberately (GODS_LAWS.md GL-19: not yet a
# public, ABI-frozen symbol) - the SAME reason gfss_color_parse_test
# above compiles color_parse.cpp/named_colors.cpp a second time instead
# of linking the hidden copy inside glintfx_library's own .so. This
# test needs named_colors.hpp's own ascii_case_insensitive_equal() too
# (selector_pseudo_vocabulary.hpp reuses it), but that function is
# fully defined INLINE in the header (no .cpp counterpart to compile
# in) - only selector_parse.cpp itself needs a second compile here.
target_sources(gfss_selector_parse_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    # GFSS-SEL-PARSE-NTH (05/09/2026): parse_anb() carries no GLINTFX_API by
    # design (GODS_LAWS.md GL-19 - it is an internal microparser, not public
    # surface), so this target cannot reach it through the shared object and
    # compiles the source directly, the same way it already does for
    # selector_parse.cpp above.
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
)

# NOEXCEPT-ALLOC-B8 fatia F5 (/var/tmp/glintfx-plan/plano-conserto-
# noexcept.md sec. "F5", GODS_LAWS.md GL-09/GL-20/GL-40): a SEPARATE
# executable from gfss_selector_parse_test above, on purpose - this one
# replaces the global operator new/delete to force an allocation
# failure (gfss_selector_parse_oom_test.cpp's own header comment), and
# two different global-operator-new overrides in the same binary would
# be an ODR collision (the same reason gfss_anb_parse_no_alloc_test
# above never shares gfss_selector_parse_test's own binary either).
# Needs the SAME second-compile pair (selector_parse.cpp/anb_parse.cpp)
# for the identical "not yet GLINTFX_API" reason as the target above.
glintfx_add_test(gfss_selector_parse_oom_test)
target_include_directories(gfss_selector_parse_oom_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_selector_parse_oom_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
)

# NOEXCEPT-ALLOC-B8 fatia F4 (/var/tmp/glintfx-plan/plano-conserto-
# noexcept.md sec. "F4", GODS_LAWS.md GL-20/GL-40): proves, by COUNTING
# (the SAME idiom err_no_alloc_test/log_no_alloc_test/gfui_complex_
# match_resource_exhausted_test above already establish), that parse_
# anb() (anb_parse.cpp) never touches the heap any more - this OWN
# executable (never gfss_selector_parse_test above) replaces the
# global operator new/delete, so it needs anb_parse.cpp compiled a
# SECOND time directly into IT, never sharing gfss_selector_parse_
# test's own binary (two different global-operator-new overrides in
# the same executable would be an ODR collision, the same reason
# gfui_complex_match_resource_exhausted_test's own CMakeLists.txt
# comment already gives).
glintfx_add_test(gfss_anb_parse_no_alloc_test)
target_include_directories(gfss_anb_parse_no_alloc_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_anb_parse_no_alloc_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
)

# GFSS-TOKENIZE-TETO (TODO.md): gltfx_gfss_tokenize() refuses a text above its
# byte or token ceiling as limit_exceeded, with no source beyond the public
# header itself, so the test links the library and nothing else.
glintfx_add_test(gfss_tokenize_ceiling_test)

# GFSS-TOKENIZE-TETO follow-up: the ceilings bound the MEMORY of the tokenizer,
# counted as operator new requests around one call (gfss_tokenize_alloc_test.cpp).
glintfx_add_test(gfss_tokenize_alloc_test)

# GFSS-SPECIFICITY (docs/plano-w6-folha-de-estilo.md fatia S-1,
# GODS_LAWS.md GL-19): specificity_of_simple()/specificity_of_compound()/
# specificity_of_complex() (src/gfss/specificity.hpp) carry no
# GLINTFX_API either - deliberately, the SAME reason every other
# internal gfss header above compiles its own .cpp a second time here
# instead of linking the hidden copy inside glintfx_library's own .so.
# This target also needs selector_parse.cpp/anb_parse.cpp (parses the
# selector text each case is built from) and specificity.cpp itself.
glintfx_add_test(gfss_specificity_test)
target_include_directories(gfss_specificity_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_specificity_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/specificity.cpp"
)

# ANIM-INTERPOLATE IN-2 (TODO.md, W9-B, GODS_LAWS.md GL-20/GL-40): scalar
# interpolation of two gfss values with the same unit, and the named refusal
# of mixed units. The implementation lives in src/gfss/ and is also part of
# glintfx_library; the test links the library, as the other gfss value tests do.
# ANIM-INTERPOLATE IN-3 (TODO.md, W9-B; cto-interp-in3.md, rows C1-C9): Oklab
# colour mix with premultiplied alpha. The unit is internal (src/gfss/).
glintfx_add_test(gfss_color_interp_test)
target_include_directories(gfss_color_interp_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_color_interp_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/color_interp.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/oklab.cpp"
)

# ANIM-INTERPOLATE IN-3 (TODO.md, W9-B; cto-interp-in3.md, rows C10 and P1-P9):
# the classification layer above value_blend (IN-2, unchanged).
glintfx_add_test(gfss_value_interp_test)
target_include_directories(gfss_value_interp_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
# Round 1 correction (cto-interp-in3.md, section 8): the list layer needs the
# parse chain for its real-declaration case (P5) and the property/keyword names.
# The property/keyword names (gltfx_gfss_property_name, gltfx_gfss_keyword_name)
# come from glintfx::glintfx, which this test already links: they are GLINTFX_API,
# and recompiling their .cpp here made the exe define symbols the header declares
# dllimport - MSVC C4273 (inconsistent dll linkage), an error under /WX on the
# Windows shared jobs. Linux hid it (the exe definition shadows the .so one).
target_sources(gfss_value_interp_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/value_interp.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/value_blend.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/color_interp.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/keyword_length.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/value_pair_class.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/value_list_interp.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/interpolation_class.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/important_flag.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_name_lookup.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_value_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_color_value.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_list_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_status.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/value_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/numeric_lexeme.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/lexical_rules.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/color_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/oklab.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/named_colors.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_component_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_longhand_apply.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_sides.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_axis_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_border_parts.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_flex_flow.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_expand.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_reset_notice.cpp"
)

glintfx_add_test(gfss_value_blend_test)
target_include_directories(gfss_value_blend_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
# value_blend.cpp has no GLINTFX_API (internal, not an ABI symbol), so the
# shared library does not export it; the test compiles it in, as gfss_selector_parse_test does.
target_sources(gfss_value_blend_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/value_blend.cpp"
)

# GFSS-VALUE (TODO.md, GODS_LAWS.md GL-17/GL-19/GL-20/GL-22/GL-27/GL-28/GL-40):
# the closed value-nature/length-unit representation (public,
# include/glintfx/gfss/value.hpp - [PMU], ratified by the project
# leader 27/08/2026) and its own single-token decoder
# (glintfx::style::detail::parse_value(), src/gfss/value_parse.hpp, NOT
# yet promoted to include/glintfx/ - GODS_LAWS.md GL-19) - see gfss_
# value_test.cpp's own header comment. Needs the SAME
# "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir every other internal
# gfss header above already adds.
glintfx_add_test(gfss_value_test)
target_include_directories(gfss_value_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# value_parse.cpp defines glintfx::style::detail::parse_value() with NO
# GLINTFX_API - deliberately (GODS_LAWS.md GL-19), the SAME reason
# gfss_color_parse_test/gfss_selector_parse_test above each compile
# their own internal .cpp a second time instead of linking the hidden
# copy inside glintfx_library's own .so. value_parse.cpp itself calls
# numeric_lexeme.hpp's own decode_number_lexeme()/decode_percentage_
# lexeme() (also not GLINTFX_API - numeric_lexeme.cpp's own header
# comment) and lexical_rules.hpp's own consume_number() (GFSS-TOKEN's
# own private grammar helper, reused here to re-derive a dimension
# token's own number/unit boundary - value_parse.cpp's own split_
# dimension_lexeme() comment) - both need their SECOND compile here
# too, or this executable fails to LINK, not merely to behave
# correctly. named_colors.hpp's own ascii_case_insensitive_equal() is
# fully INLINE (no .cpp counterpart), the SAME reason gfss_selector_
# parse_test above needs no extra source for it.
target_sources(gfss_value_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/value_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/numeric_lexeme.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/lexical_rules.cpp"
)

# GFSS-IMAGE-VALUE (R2D-IMAGE-RESOLVER, fatia R1; docs/auditoria-api-image-resolver.md):
# the reader of an image-bearing value (none / url(...) / a gradient out of
# this slice), internal in this slice (GODS_LAWS.md GL-19). It compiles its own
# .cpp a second time, the SAME reason gfss_value_test above does: the reader is
# not GLINTFX_API, so the library's hidden copy cannot be linked from here.
glintfx_add_test(gfss_image_value_test)
target_include_directories(gfss_image_value_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_image_value_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/image_value_read.cpp"
)

# GFSS-PROP-REGISTRY (TODO.md wave W4, GODS_LAWS.md GL-17/GL-19/GL-20/
# GL-26/GL-27/GL-40, docs/gfss-property-registry-v1.md - 340 lines,
# twenty-two decisions, CTO, ratified in the project leader's own
# autonomous-mode order of 05/09/2026): the closed 104-property
# registry (public, include/glintfx/gfss/property.hpp, keyword.hpp -
# [PMU], one-way door) plus its own internal applied/reserved lifecycle
# accessor (src/gfss/property_status.hpp, NOT promoted to include/
# glintfx/ - GODS_LAWS.md GL-19, the SAME "GFSS-API decides the public
# shape" reasoning value_parse.hpp/color_parse.hpp already carry for
# this slice) - see gfss_property_registry_test.cpp's own header
# comment. Needs the SAME "${PROJECT_SOURCE_DIR}/src" PRIVATE include
# dir every other internal-header consumer above already adds, for
# gfss/property_status.hpp and gfss/property_table.hpp.
glintfx_add_test(gfss_property_registry_test)
target_include_directories(gfss_property_registry_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# property_status.cpp defines glintfx::style::detail::gfss_property_
# status()/gfss_property_status_counts() with NO GLINTFX_API
# (deliberately - property_status.hpp's own header comment), the SAME
# reason gfss_value_test above compiles value_parse.cpp a second time
# instead of linking the hidden copy inside glintfx_library's own .so.
# property.cpp itself is NOT recompiled here: it defines the registry's
# THREE PUBLIC GLINTFX_API functions (gltfx_gfss_property_name/is_
# inherited/initial), already reachable through glintfx::glintfx below
# - recompiling it a second time into this executable would define
# those same public symbols twice in one binary (property_status.cpp's
# own header comment carries the full reasoning; property_table.hpp,
# the header BOTH .cpp files and this test itself include, is `inline
# constexpr` throughout, so sharing it across translation units needs
# no extra compile at all).
target_sources(gfss_property_registry_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/property_status.cpp"
)

# ANIM-INTERPOLATE IN-1 (TODO.md wave W9-B; CTO plan section 3.B): the
# closed classification of the 104 registry properties into four kinds:
# not_animatable (never becomes an animated value: the transition-* and
# animation-* properties, CSS Transitions 1 and CSS Animations 1),
# discrete (criterion I5: midpoint swap), discrete_shown_wins (criterion
# I6: visibility and display, a shown end holds for 0 < t < 1), and the
# interpolable kinds, chosen by value type. Criterion I1 is the closed
# enumeration: every property has exactly one class - see
# gfss_interpolation_class_test.cpp's own header comment. Internal only
# (src/gfss/interpolation_class.hpp, no include/ promise). The .cpp is
# recompiled here, the SAME reason gfss_property_registry_test above
# recompiles property_status.cpp: its functions carry no GLINTFX_API.
glintfx_add_test(gfss_interpolation_class_test)
target_include_directories(gfss_interpolation_class_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_interpolation_class_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/interpolation_class.cpp"
)

# GFSS-DECL-PARSE (TODO.md wave W5, GODS_LAWS.md GL-17/GL-19/GL-20/GL-22/
# GL-27/GL-28/GL-40, plan /var/tmp/glintfx-plan/gfss-decl-parse.md): the
# declaration block - parse, recovery by declaration, validation against
# the property registry's own contract (D-DP-4), `!important`, the three
# universal keywords and `currentColor` - built on top of GFSS-TOKEN's
# own token stream, GFSS-VALUE's own component decoder, GFSS-COLOR-
# PARSE's own color reader and GFSS-PROP-REGISTRY's own 104-property
# table. Needs the SAME "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir
# every other internal-header consumer above already adds.
glintfx_add_test(gfss_declaration_parse_test)
target_include_directories(gfss_declaration_parse_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# None of this fatia's own new .cpp files carry GLINTFX_API
# (deliberately - GODS_LAWS.md GL-19, the SAME "GFSS-API decides the
# public shape" reasoning every other internal gfss header above
# already carries), so this test recompiles them, and every internal
# .cpp they call into, a second time into its own object set - the SAME
# technique every other test target in this file already uses for its
# own internal dependencies (gfss_value_test/gfss_color_parse_test/
# gfss_property_registry_test above). The list is deliberately explicit,
# not glob-derived (D-090915, the plan's own SS7 risco 1: "a lista
# target_sources a mao esquecendo um .cpp novo" - this list is written
# ONCE, in this fatia's own first commit, with every source this track's
# own dependency chain needs already named).
target_sources(gfss_declaration_parse_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/important_flag.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_name_lookup.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_value_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_color_value.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_list_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_status.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/value_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/numeric_lexeme.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/lexical_rules.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/color_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/oklab.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/named_colors.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_component_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_longhand_apply.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_sides.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_axis_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_border_parts.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_flex_flow.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_expand.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_reset_notice.cpp"
)

# TIDY23-ESCAPE (clang-tidy 23 bugprone-exception-escape over the
# Microsoft STL, CI run 44764144174): the first build of
# declaration_value_check.cpp's own keyword-detail table, forced to
# fail, has to reach the caller as std::bad_alloc. Its own binary
# because that table is a function-local static, built once per
# process - see the test file's own header comment.
glintfx_add_test(gfss_keyword_detail_oom_test)
target_include_directories(gfss_keyword_detail_oom_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_keyword_detail_oom_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_value_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/value_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/numeric_lexeme.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/lexical_rules.cpp"
)

# GFSS-SHEET-PARSE (TODO.md wave W6, GODS_LAWS.md GL-17/GL-19/GL-20/GL-40):
# reads a WHOLE sheet - recovery by rule, `@media`/`@keyframes`/unknown
# at-rule dispatch - built on top of BOTH GFSS-SEL-PARSE-CORE's own
# selector reader AND GFSS-DECL-PARSE's own declaration-block reader
# (sheet_parse.cpp's own header comment). Needs the SAME
# "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir every other internal-
# header consumer above already adds.
glintfx_add_test(gfss_sheet_parse_test)
target_include_directories(gfss_sheet_parse_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# sheet_parse.cpp defines glintfx::style::detail::parse_sheet() with NO
# GLINTFX_API (GODS_LAWS.md GL-19 - not yet public, ABI-frozen surface),
# so this test recompiles it, and every internal .cpp BOTH of its own
# two dependency chains need, a second time into its own object set -
# the UNION of gfss_selector_parse_test's own list above (selector_
# parse.cpp + anb_parse.cpp) and gfss_declaration_parse_test's own list
# above (the whole declaration/shorthand chain), since parse_sheet()
# calls into both parse_selector_list() and parse_declaration_list().
target_sources(gfss_sheet_parse_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/sheet_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/important_flag.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_name_lookup.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_value_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_color_value.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_list_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_status.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/value_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/numeric_lexeme.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/lexical_rules.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/color_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/oklab.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/named_colors.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_component_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_longhand_apply.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_sides.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_axis_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_border_parts.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_flex_flow.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_expand.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_reset_notice.cpp"
)

# GFSS-SHORTHAND (TODO.md wave W6, GODS_LAWS.md GL-17/GL-19/GL-20/GL-40,
# docs/plano-w6-folha-de-estilo.md S-3): the eleven accepted shorthands'
# own expansion into longhands - shorthand_longhand_table.hpp's own
# closed family/longhand-list table, shorthand_component_split.hpp's own
# whitespace-run splitter, the five family files, and shorthand_
# expand.hpp's own dispatcher (universal keyword + family dispatch),
# built on top of GFSS-DECL-PARSE's own declaration_value_check.hpp/
# declaration_color_value.hpp/property_value_contract.hpp/property_
# table.hpp. Needs the SAME "${PROJECT_SOURCE_DIR}/src" PRIVATE include
# dir every other internal-header consumer above already adds.
glintfx_add_test(gfss_shorthand_expand_test)
target_include_directories(gfss_shorthand_expand_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_shorthand_expand_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/important_flag.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_name_lookup.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_value_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_color_value.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_list_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_status.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/value_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/numeric_lexeme.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/lexical_rules.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/color_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/oklab.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/named_colors.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_component_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_longhand_apply.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_sides.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_axis_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_border_parts.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_flex_flow.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_expand.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_reset_notice.cpp"
)

# GFSS-SHORTHAND, S-3b (TODO.md wave W6, GODS_LAWS.md GL-17/GL-19/GL-20/
# GL-40, docs/plano-w6-folha-de-estilo.md S-3b/D-W6-14, decisao do lider
# D4, 15/09/2026): the "reset acidental" warning - shorthand_reset_
# notice.hpp/.cpp's own pure atom, built on the SAME declaration
# pipeline gfss_shorthand_expand_test above already links (declaration_
# list_parse.cpp is where the atom is WIRED, D-W6-13). Same explicit,
# non-glob source list discipline as every sibling test target above.
glintfx_add_test(gfss_shorthand_reset_notice_test)
target_include_directories(gfss_shorthand_reset_notice_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_shorthand_reset_notice_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/important_flag.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_name_lookup.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_value_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_color_value.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/declaration_list_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/property_status.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/value_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/numeric_lexeme.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/lexical_rules.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/color_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/oklab.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/named_colors.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_component_split.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_longhand_apply.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_sides.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_four_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_axis_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_border_parts.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_flex_flow.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_expand.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/shorthand_reset_notice.cpp"
)

# GFSS-DECL-PARSE review remediation (achado CRITICO da revisao
# adversarial de 9266b31, GODS_LAWS.md GL-27/L-36/GL-40): the oracle that
# proves k_property_value_contracts/k_shorthand_names/
# k_refused_property_names against docs/gfss-property-registry-v1.md
# itself, read as a REAL committed file at test run time - never a
# second hand-typed copy of the same table (this file's own header
# comment carries the full reasoning). Only property_value_contract.
# hpp/refused_property_names.hpp/shorthand_name_vocabulary.hpp are
# needed (all three `inline constexpr`, header-only) plus
# gltfx_gfss_keyword_name()/gltfx_gfss_property_name() from the built
# library glintfx_add_test() already links - no extra target_sources.
glintfx_add_test(gfss_declaration_registry_doc_oracle_test)
target_include_directories(gfss_declaration_registry_doc_oracle_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(gfss_declaration_registry_doc_oracle_test PRIVATE
    "GLTFX_GFSS_REGISTRY_DOC_SOURCE=\"${PROJECT_SOURCE_DIR}/docs/gfss-property-registry-v1.md\""
)

# GFSS-COLOR-ORACLE (TODO.md, GODS_LAWS.md GL-17/GL-20/GL-27/GL-29/L-36/
# GL-40): the INDEPENDENT witness that named_colors.cpp's own 149-row
# k_table matches the real CSS Color 4 specification - see gfss_named_
# colors_doc_oracle_test.cpp's own header comment for the achado this
# closes (gfss_color_parse_test.cpp's own enumeration loop compares
# parse_color() against the SAME table it is backed by, proving only
# self-agreement). Needs src/gfss/color_parse.hpp/named_colors.hpp,
# both PRIVATE headers (GODS_LAWS.md GL-19) - the SAME
# "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir gfss_color_parse_test
# above already adds, and the SAME "compile the .cpp a second time"
# technique for the same reason (no GLINTFX_API, not in the .so's
# dynamic symbol table - see gfss_color_parse_test's own comment above
# for the full reasoning).
glintfx_add_test(gfss_named_colors_doc_oracle_test)
target_include_directories(gfss_named_colors_doc_oracle_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src")
target_sources(gfss_named_colors_doc_oracle_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/color_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/oklab.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/named_colors.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/numeric_lexeme.cpp"
)

# GLTFX_GFSS_NAMED_COLORS_FIXTURE_SOURCE_OVERRIDE - a CACHE variable,
# empty by default (the real, committed fixture below is used).
# GODS_LAWS.md L-27's own "sabotar COPIA extraida fora da arvore"
# mutation-testing discipline needs a way to point ONLY this test
# target at a mutated copy of the fixture living outside this tree,
# without ever editing the tracked fixture or this file to do it:
#   cmake -S . -B <SEPARATE build dir, never the normal one> \
#       -DGLTFX_GFSS_NAMED_COLORS_FIXTURE_SOURCE_OVERRIDE=/path/to/mutated-copy.txt
set(GLTFX_GFSS_NAMED_COLORS_FIXTURE_SOURCE_OVERRIDE "" CACHE FILEPATH
    "Override path for gfss_named_colors_doc_oracle_test's fixture - mutation testing only (GODS_LAWS.md L-27), never set for a normal build")
if(GLTFX_GFSS_NAMED_COLORS_FIXTURE_SOURCE_OVERRIDE)
    set(_gfss_named_colors_fixture_source "${GLTFX_GFSS_NAMED_COLORS_FIXTURE_SOURCE_OVERRIDE}")
else()
    set(_gfss_named_colors_fixture_source "${PROJECT_SOURCE_DIR}/tests/fixtures/css_color_4_named_colors.txt")
endif()
target_compile_definitions(gfss_named_colors_doc_oracle_test PRIVATE
    "GLTFX_GFSS_NAMED_COLORS_FIXTURE_SOURCE=\"${_gfss_named_colors_fixture_source}\""
)
unset(_gfss_named_colors_fixture_source)

# GFSS-NODE-VIEW, fatia A (TODO.md, GODS_LAWS.md GL-17/GL-19/GL-20/GL-26/
# GL-28/GL-40, ESCOPO.md SS2 decision 6): the five gltfx_node_state
# pseudo-class bits, their frozen numeric values and
# gltfx_node_state_name()/gltfx_node_state_has() - see gfui_node_
# state_test.cpp's own header comment.
glintfx_add_test(gfui_node_state_test)

# GFSS-NODE-VIEW, fatia B+C (TODO.md, GODS_LAWS.md GL-17/GL-19/GL-20/
# GL-22/GL-26/GL-28/GL-40, ESCOPO.md SS2 decision 6): the ten-entry table
# (gltfx_node_facts), the three-pointer view (gltfx_node_view), the
# attribute answer (gltfx_node_attribute) and gltfx_node_facts_first_
# missing() (fatia B), plus navigation over the two alien fixture
# trees through src/gfui/node_query.hpp's own internal forwarders
# (fatia C) - see gfui_node_view_test.cpp's own header comment. Needs
# the SAME "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir every other
# internal-header consumer above already adds, for node_query.hpp.
glintfx_add_test(gfui_node_view_test)
target_include_directories(gfui_node_view_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# GFSS-MATCH-SIMPLE (TODO.md, GODS_LAWS.md GL-17/GL-19/GL-20/GL-22/GL-28/
# GL-40, /var/tmp/glintfx-plan/gfss-match-simple-plano.md): whether a
# compound selector matches ONE node - see gfui_compound_match_test.
# cpp's own header comment for the four fatias (B state-pseudo-class
# table, C species/case/deferral over parsed text, D class-enumeration
# bitmask/repetition/fallback, E call-order proved by counting). Needs
# the SAME "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir every other
# internal-header consumer above already adds, for gfss/gfui's own
# private headers.
glintfx_add_test(gfui_compound_match_test)
target_include_directories(gfui_compound_match_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# compound_match.cpp and selector_parse.cpp define glintfx::gfui::
# detail::match_compound()/glintfx::style::detail::parse_selector_
# list() with NO GLINTFX_API - deliberately (GODS_LAWS.md GL-19), the
# SAME reason gfss_selector_parse_test above compiles selector_parse.
# cpp a second time instead of linking the hidden copy inside glintfx_
# library's own .so. This test needs the real parser AND the real
# matcher, so both get the same second compile.
target_sources(gfui_compound_match_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/compound_match.cpp"
    # GFSS-MATCH-ATTR/GFSS-MATCH-STRUCT (TODO.md, wave W5): compound_
    # match.cpp's own match_compound() now calls into attribute_match.
    # cpp/structural_match.cpp directly (compound_match.hpp's own
    # updated header comment) - this second compile needs both or the
    # link fails, the exact same reason it already needed selector_
    # parse.cpp above.
    "${PROJECT_SOURCE_DIR}/src/gfui/attribute_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/structural_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
)

# GFSS-MATCH-ATTR (TODO.md, GODS_LAWS.md GL-17/GL-19/GL-20/GL-22/GL-40):
# whether ONE attribute simple selector ("[foo]", "[foo=bar]", the six
# comparison operators) holds against ONE node, plus its wiring into
# compound_match.cpp's own match_compound() - see gfui_match_attr_test.
# cpp's own header comment for the two fatias (A the evaluator alone,
# B through real parsed selector text). Needs the SAME
# "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir every other internal-
# header consumer above already adds, for gfss/gfui's own private
# headers.
glintfx_add_test(gfui_match_attr_test)
target_include_directories(gfui_match_attr_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# attribute_match.cpp/compound_match.cpp/selector_parse.cpp define
# glintfx::gfui::detail::attribute_selector_holds()/match_compound()/
# glintfx::style::detail::parse_selector_list() with NO GLINTFX_API -
# deliberately (GODS_LAWS.md GL-19), the SAME reason gfui_compound_
# match_test above compiles compound_match.cpp/selector_parse.cpp a
# second time instead of linking the hidden copy inside glintfx_
# library's own .so.
target_sources(gfui_match_attr_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/compound_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/attribute_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/structural_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
)

# GFSS-MATCH-STRUCT (TODO.md, GODS_LAWS.md GL-17/GL-19/GL-20/GL-40): the
# eleven structural pseudo-classes (first/last/only-child, first/last/
# only-of-type, :empty, and the four An+B functions nth-child/nth-
# last-child/nth-of-type/nth-last-of-type), plus their wiring into
# compound_match.cpp's own match_compound() - see gfui_match_struct_
# test.cpp's own header comment for the three fatias (A the seven
# simple evaluators, B the four An+B ones, C through real parsed
# selector text). Needs the SAME "${PROJECT_SOURCE_DIR}/src" PRIVATE
# include dir every other internal-header consumer above already adds.
glintfx_add_test(gfui_match_struct_test)
target_include_directories(gfui_match_struct_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# Same second-compile reasoning as gfui_match_attr_test immediately
# above - structural_match.cpp/attribute_match.cpp/compound_match.cpp/
# selector_parse.cpp/anb_parse.cpp carry no GLINTFX_API either.
target_sources(gfui_match_struct_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/compound_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/attribute_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/structural_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
)

# NOEXCEPT-ALLOC-B8 fatia F4 (/var/tmp/glintfx-plan/plano-conserto-
# noexcept.md sec. "F4", GODS_LAWS.md GL-20/GL-22/GL-40; ESCOPO.md
# "Ordem de produto de 15/09/2026", Decisao 8): ":nth-child(2n+1)"
# reached at MATCH TIME, through match_compound() - this OWN
# executable (never gfui_match_struct_test above) replaces the global
# operator new/delete to force allocation to fail on demand, so it
# needs the SAME five files compiled a SECOND time directly into IT,
# never sharing gfui_match_struct_test's own binary (two different
# global-operator-new overrides in the same executable would be an
# ODR collision, the same reason gfui_complex_match_resource_
# exhausted_test's own CMakeLists.txt comment already gives).
glintfx_add_test(gfui_nth_child_oom_test)
target_include_directories(gfui_nth_child_oom_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfui_nth_child_oom_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/compound_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/attribute_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/structural_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
)

# GFSS-MATCH-COMBINE (TODO.md, GODS_LAWS.md GL-17/GL-19/GL-20/GL-22/GL-28/
# GL-40, docs/plano-w6-folha-de-estilo.md fatia S-2): whether a WHOLE
# complex selector (compounds glued by the four combinators) matches
# ONE subject node, right to left, with backtrack - see gfui_complex_
# match_test.cpp's own header comment for the matrix, the `:not()`/
# `:scope` cases, and the call-counting proof of direction. Needs the
# SAME "${PROJECT_SOURCE_DIR}/src" PRIVATE include dir every other
# internal-header consumer above already adds.
glintfx_add_test(gfui_complex_match_test)
target_include_directories(gfui_complex_match_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# Same second-compile reasoning as gfui_match_struct_test immediately
# above (F7 of the plan: no file in this track exports GLINTFX_API) -
# plus the three files this fatia itself adds.
target_sources(gfui_complex_match_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/compound_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/attribute_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/structural_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/combinator_step.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/deferred_simple_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/complex_match.cpp"
)

# GFUI-VERDICT-RESOURCE-EXHAUSTED (TODO.md, GODS_LAWS.md GL-20/GL-40;
# ESCOPO.md "Ordem de produto de 15/09/2026", Decisao 8; docs/plano-
# w6-folha-de-estilo.md SS11): match_complex() is `noexcept` AND
# allocates its own explicit std::vector<frame> stack - this OWN
# executable (never gfui_complex_match_test above) replaces the global
# operator new/delete to force that allocation to fail on demand, so
# it needs complex_match.cpp/deferred_simple_match.cpp compiled a
# SECOND time directly into IT, never sharing gfui_complex_match_test's
# own binary - two different global-operator-new overrides in the same
# executable would be an ODR collision, the exact reason err_context_
# test's own header comment gives for giving every OOM-forcing case
# its own glintfx_add_test() executable in the first place.
glintfx_add_test(gfui_complex_match_resource_exhausted_test)
target_include_directories(gfui_complex_match_resource_exhausted_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src")
target_sources(gfui_complex_match_resource_exhausted_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/gfss/selector_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/escape_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/compound_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/attribute_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/structural_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfss/anb_parse.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/combinator_step.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/deferred_simple_match.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfui/complex_match.cpp"
)

# GODS_LAWS.md GL-40, INBOX achado 1 of 26/08/2026 ("o portao passa, mas
# nao diz o que verificou"): glintfx_test::format_patch_diagnostic()
# lives OUTSIDE harness/win_dll_alloc_hook.hpp's `#if defined(_WIN32)`
# guard on purpose, so this cross-platform gate can prove it red/green
# here - see win_dll_alloc_hook_format_test.cpp's own header comment
# for the declared downgrade on the Windows-only half it does not
# touch.
glintfx_add_test(win_dll_alloc_hook_format_test)

# GODS_LAWS.md GL-40, INBOX achado 2 of 26/08/2026 ("restauracao de
# protecao de memoria sem conferir retorno"):
# glintfx_test::detail::format_protect_restore_failure() lives OUTSIDE
# the same guard for the same reason - see
# win_dll_alloc_hook_protect_restore_format_test.cpp's own header
# comment.
glintfx_add_test(win_dll_alloc_hook_protect_restore_format_test)

# X-0 (TODO.md, GODS_LAWS.md GL-09/GL-40): win32_runner_probe_test.cpp's
# whole body lives inside `#if defined(_WIN32)` (see that file's own
# header comment for why) - registering it unconditionally would ask
# every non-Windows leg of the five-platform matrix to link an empty
# translation unit with zero registered cases. Guarded here instead,
# with the SAME "declared absence, not silence" shape
# src/platform/CMakeLists.txt's own WIN32/UNIX branch already uses
# (GODS_LAWS.md GL-40: a gate that is skipped must say so, never just
# not run). user32 carries CreateWindowExW/RegisterClassExW/
# DestroyWindow/PeekMessageW - Win32 counts as system API for the
# dependency-zero rule (GODS_LAWS.md GL-07), same category as
# libwayland-client on Linux.
#
# opengl32/gdi32 were added for X-GL-0 (docs/plano-w6a-janela.md sec.
# 2.2 row 2): the file's own new cases call ChoosePixelFormat/
# SetPixelFormat (Gdi32.lib/Gdi32.dll per their own Microsoft Learn
# pages) and wglCreateContext/wglMakeCurrent/wglDeleteContext/
# wglGetProcAddress/glGetString (Opengl32.lib/Opengl32.dll per theirs) -
# same dependency-zero reasoning as user32 above: both are Windows
# system libraries this probe links against directly, never a header
# or library this project vendors or ships.
if(WIN32)
    glintfx_add_test(win32_runner_probe_test)
    # wgl_srgb_pixel_format.hpp (D-SRGB-2, S6): header-only, no <windows.h>, read from src/.
    target_include_directories(win32_runner_probe_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(win32_runner_probe_test PRIVATE user32 opengl32 gdi32)
else()
    message(STATUS "glintfx: win32_runner_probe_test skipped (Windows-only probe, see its own header comment)")
endif()

# APP-API, criterion 11 (plan, section 2): a program with a plain main() must start,
# run its static constructors, read the library and return its exit code when it is a
# WINDOW program with no console. The same app_entry_probe.cpp is built twice: a console
# program, and a window program (WIN32 = /SUBSYSTEM:WINDOWS). The window build takes
# /ENTRY:mainCRTStartup, so the C runtime starts and runs the static constructors; the
# linker's default for a window program is WinMainCRTStartup, which wants WinMain.
# tests/tools/check_app_entry_probe.py runs both builds and checks the exit code, the
# marker file the static destructor writes, the PE subsystem field, and a time limit.
# Windows only: there is no subsystem to test elsewhere.
if(WIN32)
    # GLINTFX_PYTHON3_EXECUTABLE is found further down this file, so this block finds
    # its own interpreter.
    find_program(GLINTFX_APP_ENTRY_PYTHON NAMES python3 python REQUIRED)
    add_executable(app_entry_console_probe app_entry_probe.cpp)
    add_executable(app_entry_window_probe WIN32 app_entry_probe.cpp)
    foreach(probe app_entry_console_probe app_entry_window_probe)
        target_link_libraries(${probe} PRIVATE glintfx::glintfx)
        glintfx_apply_compile_options(${probe})
        glintfx_copy_runtime_dlls_after_build(${probe})
    endforeach()
    # MSVC only: the plan does not promise MinGW or clang-cl in v1.
    if(MSVC)
        target_link_options(app_entry_window_probe PRIVATE "/ENTRY:mainCRTStartup")
    endif()
    # The probe returns 19 plus the library's minor version (see app_entry_probe.cpp).
    math(EXPR app_entry_expect_code "19 + ${PROJECT_VERSION_MINOR}")
    add_test(
        NAME app_entry_probe_test
        COMMAND "${GLINTFX_APP_ENTRY_PYTHON}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_app_entry_probe.py"
            --console "$<TARGET_FILE:app_entry_console_probe>"
            --window "$<TARGET_FILE:app_entry_window_probe>"
            --marker-dir "${CMAKE_CURRENT_BINARY_DIR}"
            --expect-code "${app_entry_expect_code}"
    )
    # The probe writes its marker file into CMAKE_CURRENT_BINARY_DIR (--marker-dir), so it writes the build folder
    # and takes the same RESOURCE_LOCK as its neighbours (ctest_parallel_policy_test, rule for "escreve").
    set_tests_properties(app_entry_probe_test PROPERTIES LABELS unit RESOURCE_LOCK glintfx_build_dir)
endif()

# APP-MAIN (arguments), end to end: the program's entry hands its arguments to the library and the
# library gives them to gltfx_app_main, as UTF-8, on every system. One child source, built in
# variants (tests/app_main_arguments_child.cpp): entry (main.hpp's own entry, every system), own
# (gltfx_run_main(0, nullptr) with GLINTFX_MAIN_HANDLED, every system) and window (WinMain from
# main.hpp, Windows only). The driver tests/tools/check_app_main_arguments.py runs them one at a
# time and checks the report against values it decides itself. The children never open a window
# and never start a process, so the test runs on the host (GL-09). The driver needs its own
# interpreter, found here, as the probe block above does.
find_program(GLINTFX_APP_MAIN_ARGS_PYTHON NAMES python3 python REQUIRED)
add_executable(app_main_arguments_entry_child app_main_arguments_child.cpp)
add_executable(app_main_arguments_own_child app_main_arguments_child.cpp)
target_compile_definitions(app_main_arguments_own_child PRIVATE GLINTFX_ARGS_CHILD_OWN_ENTRY)
set(app_main_arguments_children app_main_arguments_entry_child app_main_arguments_own_child)
if(WIN32)
    add_executable(app_main_arguments_window_child WIN32 app_main_arguments_child.cpp)
    list(APPEND app_main_arguments_children app_main_arguments_window_child)
endif()
foreach(child ${app_main_arguments_children})
    target_link_libraries(${child} PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(${child})
    if(WIN32)
        target_compile_definitions(${child} PRIVATE _CRT_SECURE_NO_WARNINGS)
        glintfx_copy_runtime_dlls_after_build(${child})
    endif()
endforeach()
set(app_main_arguments_variants
    --variant entry=$<TARGET_FILE:app_main_arguments_entry_child>
    --variant own=$<TARGET_FILE:app_main_arguments_own_child>)
if(WIN32)
    list(APPEND app_main_arguments_variants
        --variant window=$<TARGET_FILE:app_main_arguments_window_child>)
endif()
add_test(
    NAME app_main_arguments_test
    COMMAND "${GLINTFX_APP_MAIN_ARGS_PYTHON}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_app_main_arguments.py"
        ${app_main_arguments_variants}
        --report-dir "${CMAKE_CURRENT_BINARY_DIR}"
        --timeout 20
)
set_tests_properties(app_main_arguments_test PROPERTIES LABELS unit RESOURCE_LOCK glintfx_build_dir)

# APP-MAIN 2 error report (plan "caixa de erro A", DC-5 and DC-6): the pure console and stderr rules.
# Compiles its one source directly, no window and no system handle; runs on every system (GL-04).
glintfx_add_test(error_report_rules_test)
target_include_directories(error_report_rules_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(error_report_rules_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/error_report_rules.cpp"
)
target_compile_definitions(error_report_rules_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# APP-MAIN 2 error report, end to end (plan "caixa de erro A", W-A2, W-A3, W-A4). Two children from one
# source (tests/app_main_error_report_child.cpp): entry (main.hpp, every system; window is its WIN32 twin
# on Windows) and probe (the platform error report called directly, every system). The driver
# tests/tools/check_app_main_error_report.py decides the expected values itself. No child opens a
# window: the entry is refused at the callbacks step, before any port (GODS_LAWS.md GL-09).
find_program(GLINTFX_APP_MAIN_ERROR_REPORT_PYTHON NAMES python3 python REQUIRED)
add_executable(app_main_error_report_entry_child "${CMAKE_CURRENT_SOURCE_DIR}/app_main_error_report_child.cpp")
target_link_libraries(app_main_error_report_entry_child PRIVATE glintfx::glintfx)
glintfx_apply_compile_options(app_main_error_report_entry_child)
add_executable(app_main_error_report_probe_child "${CMAKE_CURRENT_SOURCE_DIR}/app_main_error_report_child.cpp")
target_compile_definitions(app_main_error_report_probe_child PRIVATE GLINTFX_ERR_CHILD_PROBE)
target_include_directories(app_main_error_report_probe_child PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(app_main_error_report_probe_child PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/error_report_rules.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/$<IF:$<BOOL:${WIN32}>,win32,wayland>/error_report.cpp"
)
glintfx_apply_compile_options(app_main_error_report_probe_child)
set(app_main_error_report_children app_main_error_report_entry_child app_main_error_report_probe_child)
set(app_main_error_report_args
    --entry $<TARGET_FILE:app_main_error_report_entry_child>
    --probe $<TARGET_FILE:app_main_error_report_probe_child>)
if(WIN32)
    add_executable(app_main_error_report_window_child WIN32 "${CMAKE_CURRENT_SOURCE_DIR}/app_main_error_report_child.cpp")
    target_link_libraries(app_main_error_report_window_child PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(app_main_error_report_window_child)
    target_compile_definitions(app_main_error_report_probe_child PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(app_main_error_report_probe_child PRIVATE user32)
    glintfx_copy_runtime_dlls_after_build(app_main_error_report_entry_child)
    glintfx_copy_runtime_dlls_after_build(app_main_error_report_window_child)
    list(APPEND app_main_error_report_children app_main_error_report_window_child)
    list(APPEND app_main_error_report_args --window $<TARGET_FILE:app_main_error_report_window_child>)
endif()
add_test(
    NAME app_main_error_report_test
    COMMAND "${GLINTFX_APP_MAIN_ERROR_REPORT_PYTHON}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_app_main_error_report.py"
        ${app_main_error_report_args}
        --report-dir "${CMAKE_CURRENT_BINARY_DIR}"
        --timeout 6
)
# The driver's per-case waits add up to less than half of the TIMEOUT, so a failure is read case by
# case.
set_tests_properties(app_main_error_report_test PROPERTIES LABELS unit RESOURCE_LOCK glintfx_build_dir TIMEOUT 120)
if(WIN32)
    # The driver takes a console of its own (and the box, next slice): nothing runs beside it.
    set_tests_properties(app_main_error_report_test PROPERTIES RUN_SERIAL TRUE)
endif()
# The driver's verdict must print under a cp1252 console (CI job 321): a path outside that code page
# is printed in a FAIL line. No child is built for this test; it runs the driver on missing files.
# glintfx-blob: fora - forma sem --selftest (roda o script direto, pelo GLINTFX_APP_MAIN_ERROR_REPORT_PYTHON); coberto pelo ctest do preci
add_test(
    NAME app_main_error_report_cp1252_test
    COMMAND "${GLINTFX_APP_MAIN_ERROR_REPORT_PYTHON}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/app_main_error_report_cp1252_selftest.py"
)
set_tests_properties(app_main_error_report_cp1252_test PROPERTIES LABELS selftest TIMEOUT 120)

# APP-MAIN (arguments), pure atom: the NUL-separated block (the /proc/self/cmdline form) becomes an
# argument list, on every system. The Linux reader of that block is tested apart, Linux only.
glintfx_add_test(argument_list_nul_separated_test)
target_include_directories(argument_list_nul_separated_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(argument_list_nul_separated_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/core/argument_list.cpp"
)

if(NOT WIN32)
    glintfx_add_test(linux_argument_file_test)
    target_include_directories(linux_argument_file_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(linux_argument_file_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/core/argument_list.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/system_arguments.cpp"
    )
endif()

# GL-LOADER (TODO.md, GODS_LAWS.md GL-07 EXCECAO No 1): the minimal XML
# pull reader tools/gl_registry_codegen/xml_reader.hpp/.cpp uses to walk
# the vendored gl.xml at build time - see gl_xml_reader_test.cpp's own
# header comment. Linked against gl_registry_codegen_lib, NOT
# glintfx::glintfx (this tool never enters the shipped library), so it
# is registered directly instead of through glintfx_add_test().
add_executable(gl_xml_reader_test gl_xml_reader_test.cpp)
target_link_libraries(gl_xml_reader_test PRIVATE gl_registry_codegen_lib glintfx_test_harness)
glintfx_apply_compile_options(gl_xml_reader_test)
add_test(NAME gl_xml_reader_test COMMAND gl_xml_reader_test)
set_tests_properties(gl_xml_reader_test PROPERTIES LABELS unit)

# GL-LOADER: gl.xml's own vocabulary (<commands>, <feature>, <require>,
# <remove>) resolved into the plain domain model - see
# gl_registry_parser_test.cpp's own header comment.
add_executable(gl_registry_parser_test gl_registry_parser_test.cpp)
target_link_libraries(gl_registry_parser_test PRIVATE gl_registry_codegen_lib glintfx_test_harness)
glintfx_apply_compile_options(gl_registry_parser_test)
add_test(NAME gl_registry_parser_test COMMAND gl_registry_parser_test)
set_tests_properties(gl_registry_parser_test PROPERTIES LABELS unit)

# GL-LOADER: the ONE hand-written, tested mechanism the GENERATED GL
# 3.3 core loader calls 344 times - see gl_proc_address_assign_test.cpp
# and src/render/gl_proc_address.hpp's own header comments. Header-only
# (no .cpp, no glintfx_library dependency): PROJECT_SOURCE_DIR/src is
# added directly so "render/gl_proc_address.hpp" resolves the same way
# the GENERATED gl_functions.cpp will reach it (src/render/CMakeLists.txt
# adds that same directory as a PRIVATE include dir on glintfx_library).
add_executable(gl_proc_address_assign_test gl_proc_address_assign_test.cpp)
target_include_directories(gl_proc_address_assign_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(gl_proc_address_assign_test PRIVATE glintfx_test_harness)
glintfx_apply_compile_options(gl_proc_address_assign_test)
add_test(NAME gl_proc_address_assign_test COMMAND gl_proc_address_assign_test)
set_tests_properties(gl_proc_address_assign_test PROPERTIES LABELS unit)

# NOEXCEPT-ALLOC-B8 fatia F1 (/var/tmp/glintfx-plan/plano-conserto-
# noexcept.md sec. "F1", GODS_LAWS.md GL-04/GL-20/L-33): unit coverage of
# the shared, allocation-free copy_nul_terminated() atom itself
# (src/platform/nul_terminated_name.hpp) - pure template, no OS header,
# unguarded on all five systems, the same shape check_layers.py's own
# tests use. Header-only, same "no glintfx_library dependency" shape
# gl_proc_address_assign_test right above already uses.
add_executable(proc_name_buffer_test proc_name_buffer_test.cpp)
target_include_directories(proc_name_buffer_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(proc_name_buffer_test PRIVATE glintfx_test_harness)
glintfx_apply_compile_options(proc_name_buffer_test)
add_test(NAME proc_name_buffer_test COMMAND proc_name_buffer_test)
set_tests_properties(proc_name_buffer_test PROPERTIES LABELS unit)

# GL-LOADER: the resolved GL 3.3 core command list rendered into the
# TEXT of the two generated files - see gl_loader_codegen_test.cpp's own
# header comment.
add_executable(gl_loader_codegen_test gl_loader_codegen_test.cpp)
target_link_libraries(gl_loader_codegen_test PRIVATE gl_registry_codegen_lib glintfx_test_harness)
glintfx_apply_compile_options(gl_loader_codegen_test)
add_test(NAME gl_loader_codegen_test COMMAND gl_loader_codegen_test)
set_tests_properties(gl_loader_codegen_test PROPERTIES LABELS unit)

# GL-LOADER: hand-written SHA-256 (GODS_LAWS.md GL-07: no OpenSSL/
# libcrypto dependency for this build-time tool either) - see
# gl_sha256_test.cpp's own header comment.
add_executable(gl_sha256_test gl_sha256_test.cpp)
target_link_libraries(gl_sha256_test PRIVATE gl_registry_codegen_lib glintfx_test_harness)
glintfx_apply_compile_options(gl_sha256_test)
add_test(NAME gl_sha256_test COMMAND gl_sha256_test)
set_tests_properties(gl_sha256_test PROPERTIES LABELS unit)

# GL-LOADER (GODS_LAWS.md GL-40): the CLI itself, end to end, proving the
# required controls at the process-exit-code level - positive
# (the real vendored file with its real, matching sha256 succeeds),
# negative (a deliberately wrong --expect-sha256 reproves, GODS_LAWS.md
# GL-07 EXCECAO No 1 obligation 3), and empty-scan (a well-formed
# registry that resolves ZERO GL functions reproves, never a silent
# success - the exact defect class GL-40 exists to forbid). WILL_FAIL
# TRUE is CTest's own mechanism for "this process MUST exit non-zero",
# no shell script needed. GLINTFX_GL_XML_SHA256 comes from src/render/
# CMakeLists.txt's own file(SHA256 ...) call (CACHE INTERNAL, computed
# once, single source of truth with the real build wiring).
# glintfx-build-dir: private-subdir - tests/gl_registry_codegen_cli_out/real/ (MEDIDO 29/09/2026 pelo CTO: cria gl_functions.cpp e .hpp so' ali)
add_test(
    NAME gl_registry_codegen_real_vendored_file_succeeds_test
    COMMAND gl_registry_codegen
        "${PROJECT_SOURCE_DIR}/third_party/khronos/gl.xml"
        "${CMAKE_CURRENT_BINARY_DIR}/gl_registry_codegen_cli_out/real"
        "3.3"
        "--expect-sha256=${GLINTFX_GL_XML_SHA256}"
)
set_tests_properties(gl_registry_codegen_real_vendored_file_succeeds_test PROPERTIES LABELS unit)

# glintfx-build-dir: private-subdir - tests/gl_registry_codegen_cli_out/sha_mismatch/ (subdiretorio proprio; reprova antes de escrever, medido 29/09/2026)

add_test(
    NAME gl_registry_codegen_sha_mismatch_reproves_test
    COMMAND gl_registry_codegen
        "${PROJECT_SOURCE_DIR}/third_party/khronos/gl.xml"
        "${CMAKE_CURRENT_BINARY_DIR}/gl_registry_codegen_cli_out/sha_mismatch"
        "3.3"
        "--expect-sha256=0000000000000000000000000000000000000000000000000000000000000000"
)
set_tests_properties(gl_registry_codegen_sha_mismatch_reproves_test PROPERTIES LABELS unit WILL_FAIL TRUE)

# glintfx-build-dir: private-subdir - tests/gl_registry_codegen_cli_out/empty/ (subdiretorio proprio; reprova antes de escrever, medido 29/09/2026)

add_test(
    NAME gl_registry_codegen_empty_registry_reproves_test
    COMMAND gl_registry_codegen
        "${CMAKE_CURRENT_SOURCE_DIR}/gl_registry_codegen_fixtures/empty_registry.xml"
        "${CMAKE_CURRENT_BINARY_DIR}/gl_registry_codegen_cli_out/empty"
        "3.3"
)
set_tests_properties(gl_registry_codegen_empty_registry_reproves_test PROPERTIES LABELS unit WILL_FAIL TRUE)

# CODEGEN-NUMCONV: this tool used to have a SECOND, unchecked
# text-to-number conversion in main.cpp's own parse_max_version_argument()
# - std::stod() on a malformed max-version argument threw
# std::invalid_argument straight past main(), std::terminate()d, and
# SIGABRT'd with a message that never even named the bad argument text.
# Deliberately NOT WILL_FAIL-only (like the gates above): the OLD,
# broken behavior ALSO exits non-zero (a crash's return code is
# non-zero too), so a plain "did the process fail" check would stay
# green across the regression this test exists to catch.
# The exit code (1, from fail() in main.cpp) and the exact diagnostic line are both checked by
# tests/tools/expect_exit_and_line.cmake (D-W8-114): the CLEAN parse_decimal_number()-plus-fail()
# message this tool now prints, naming both the culprit ARGUMENT ("argumento max-version")
# and the culprit VALUE (the exact invalid text), never the generic libstdc++ terminate() banner
# the crash used to print. The executor sits in front of the command because ctest resolves a target
# name only in the first COMMAND token, so the binary is passed as $<TARGET_FILE:...>.
# glintfx-build-dir: private-subdir - tests/gl_registry_codegen_cli_out/bad_max_version/ (subdiretorio proprio; reprova antes de escrever, medido 29/09/2026)
add_test(
    NAME gl_registry_codegen_bad_max_version_argument_reproves_test
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=1"
        "-DEXPECT_LINE=gl_registry_codegen: argumento max-version nao e um numero decimal valido: 'nao-e-numero'"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "$<TARGET_FILE:gl_registry_codegen>"
        "${CMAKE_CURRENT_SOURCE_DIR}/gl_registry_codegen_fixtures/empty_registry.xml"
        "${CMAKE_CURRENT_BINARY_DIR}/gl_registry_codegen_cli_out/bad_max_version"
        "nao-e-numero"
)
set_tests_properties(gl_registry_codegen_bad_max_version_argument_reproves_test PROPERTIES
    LABELS unit)

# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(
    NAME expect_exit_and_line_selftest
    COMMAND "${CMAKE_COMMAND}" -DSELFTEST=ON
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake"
)
set_tests_properties(expect_exit_and_line_selftest PROPERTIES LABELS selftest
    FAIL_REGULAR_EXPRESSION "FALHOU")

# Guard against PASS_REGULAR_EXPRESSION coming back (D-W8-114, L-36): fails on any non-comment use of it
# in this file, and on a number of sites (the executor followed by `--`) other than the exact count in
# tests/tools/check_no_pass_regex.cmake.
add_test(
    NAME no_pass_regex_test
    COMMAND "${CMAKE_COMMAND}" "-DREGISTRY=${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_no_pass_regex.cmake"
)
set_tests_properties(no_pass_regex_test PROPERTIES LABELS "consume;ferramenta_ci")

# The guard's own selftest (D-W8-149, L-36): nine synthetic registries, in memory, with the counts and the
# verdict fixed before the run. Not through the executor: that would make it a site and inflate the count it
# protects.
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(
    NAME check_no_pass_regex_selftest
    COMMAND "${CMAKE_COMMAND}" -DSELFTEST=ON
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_no_pass_regex.cmake"
)
set_tests_properties(check_no_pass_regex_selftest PROPERTIES LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# The ONE value of the filter that keeps MEASURED and SCANCOUNT lines out of a selftest's output (D-W8-200), and
# its guard (D-W8-201): every decided leak sample caught, no clean line caught, the two owners setting it through
# the variable after this include(), and no filter of that kind written by hand. Not through the executor: that
# would make it a site of check_no_pass_regex.cmake.
include("${CMAKE_CURRENT_SOURCE_DIR}/tools/measured_leak_filter.cmake")
add_test(
    NAME measured_leak_filter_test
    COMMAND "${CMAKE_COMMAND}" "-DREGISTRY=${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/measured_leak_filter.cmake"
)
set_tests_properties(measured_leak_filter_test PROPERTIES LABELS consume)

# The guard's own selftest (D-W8-201, L-36): the controls over values and texts built in memory.
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(
    NAME measured_leak_filter_selftest
    COMMAND "${CMAKE_COMMAND}" -DSELFTEST=ON
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/measured_leak_filter.cmake"
)
set_tests_properties(measured_leak_filter_selftest PROPERTIES LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# Wayland protocol binding link gate (WL-PROTO, GODS_LAWS.md GL-05/GL-07):
# proves the wayland-scanner build step (cmake/GlintfxWaylandProtocols.cmake,
# src/platform/wayland/) actually turns the SYSTEM xdg-shell.xml into a
# header this TU can #include and a symbol it can reference. Linux/
# Wayland-only slice, same declared downgrade as the other if(UNIX)
# gates in this file: Windows has no Wayland backend by design
# (GODS_LAWS.md GL-05).
#
# glintfx_add_wayland_xdg_shell_binding() is called a SECOND time here,
# on wl_proto_link_test itself, not only on glintfx_library
# (src/platform/wayland/CMakeLists.txt) - deliberately, and NOT a
# duplicate of that call: wayland-scanner's private-code mode marks
# every generated interface WL_PRIVATE, i.e.
# __attribute__((visibility("hidden"))) (measured live in the
# generated xdg-shell-protocol.c; wayland-scanner's own --help text
# calls private-code "strongly recommended" over public-code for
# exactly this reason - GODS_LAWS.md GL-19 wants the same thing, the
# public surface must not move). A HIDDEN symbol never enters a shared
# library's dynamic symbol table, so a SEPARATE executable linking
# against glintfx::glintfx cannot resolve xdg_wm_base_interface across
# that .so boundary - proven live: the first cut of this gate linked
# only against the library and failed with "undefined reference to
# `xdg_wm_base_interface'" even though the symbol existed, HIDDEN,
# inside libglintfx.so's own object. The fix respects the hidden
# visibility instead of fighting it (no hand-written edit of the
# generated file, no switch to public-code, no export macro added to
# a 100%-generated .c - any of those would either violate "no
# hand-written C line" or reopen the exact cross-DSO symbol-collision
# risk private-code exists to avoid): the function is idempotent
# (cmake/GlintfxWaylandProtocols.cmake reuses the same generated
# .h/.c the moment they already exist) and simply compiles the SAME
# generated xdg-shell-protocol.c a second time, into THIS executable's
# own object set - exactly the shape a real Wayland application takes
# when it wants to unit-test its own protocol binding: header and
# private-code compiled into the SAME link unit, no DSO boundary
# involved. This still proves everything the fatia's scope calls for:
# the generation step runs from the system XML, the header is reachable
# from a plain C++ TU wrapped in extern "C", and the compiled data is
# correct (name "xdg_wm_base") - it does not, and should not, prove
# that a hidden private-code symbol crosses a library boundary, because
# GODS_LAWS.md GL-19 does not want it to.
if(UNIX)
    glintfx_add_test(wl_proto_link_test)
    glintfx_add_wayland_xdg_shell_binding(wl_proto_link_test)
endif()

# ARCH-PORTS (TODO.md, GODS_LAWS.md GL-19/GL-20/GL-22/GL-40): the display
# connection port, proved OS-agnostically below, plus the one Wayland-
# only adapter case that stays if(UNIX)-guarded further down
# (display_connect_failure_test).
#
# "${PROJECT_SOURCE_DIR}/src" PRIVATE on each: the SAME pattern
# gfss_tokenizer_test/gfss_color_parse_test above already use to reach
# src/gfss/'s own private headers - here it makes "platform/port/*.hpp"
# and "platform/wayland/*.hpp" resolvable as quoted includes.
# "fake/fake_display_adapter.hpp" needs no extra include dir: every
# test target already inherits glintfx_test_harness's own PUBLIC
# "${CMAKE_CURRENT_SOURCE_DIR}" (= tests/) include dir through
# glintfx_add_test()'s PRIVATE link to it.
#
# The cases below used to sit inside the if(UNIX) guard that
# still wraps display_connect_failure_test further down, on the theory
# that everything in this ARCH-PORTS block was Wayland-only. That
# theory was wrong for these three (GODS_LAWS.md GL-04, "comportamento
# igual em todo sistema", achado de 03/09/2026): global_catalog.{hpp,
# cpp} include only <cstdint>/<string>/<string_view>/<vector>/
# <algorithm>/<new> (every "wl_" mention in the header is a comment,
# not a type), and display_port_concept_test.cpp/display_connection_
# fake_test.cpp exercise display_connection_port/display_connection<A>
# purely through fake_display_adapter and a deliberately deficient
# local type - no Wayland type reachable from either TU. Guarding them
# meant these cases silently never ran on Windows; they are
# registered unconditionally now, same as asset_load_test/
# hygiene_coverage_test/spdx_test above.
#
# WL-DISPLAY fatia A (TODO.md, GODS_LAWS.md GL-19/GL-20): the pure
# global catalog.
glintfx_add_test(global_catalog_test)
target_include_directories(global_catalog_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(global_catalog_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
)

# display_connection_port itself: the fake_display_adapter positive
# control and the missing_close negative control. This TU used to also
# static_assert that wayland_display_adapter satisfies the concept -
# that assertion is gone from here now, not moved: src/platform/
# wayland/selected_display_adapter_check.cpp already proves the exact
# same fact (selected_display_adapter is a plain `using` alias for
# wayland_display_adapter, not a distinct type) unconditionally, as
# part of glintfx_library itself, on every configure that enters
# src/platform/wayland/ at all - repeating it here as a SEPARATE,
# if(UNIX)-guarded ctest case added no coverage this file's own build
# did not already have, and dropping it is what makes this TU, and
# this ctest case, genuinely OS-agnostic instead of only OS-agnostic
# in its first two thirds.
glintfx_add_test(display_port_concept_test)
target_include_directories(display_port_concept_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

glintfx_add_test(display_connection_fake_test)
target_include_directories(display_connection_fake_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# W-D' (docs/plano-w6a-janela.md fatia 6): display_backend_port, the
# sibling concept display_connection_port.hpp's own header comment
# promised - see display_backend_port_concept_test.cpp's own header
# comment for why fake_display_adapter is reused UNCHANGED as this
# concept's own NEGATIVE control instead of being extended with a
# pump_events() it was never meant to carry. OS-agnostic, same
# reasoning as the cases just above (no Wayland/Win32 type
# reachable from this TU).
glintfx_add_test(display_backend_port_concept_test)
target_include_directories(display_backend_port_concept_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# W-C' (docs/plano-w6a-janela.md fatia 4, GODS_LAWS.md GL-04): the
# window's neutral state, its text-field validation, and the seat's
# input-device-class facts - all five files below are OS-agnostic (no
# Wayland or Win32 type reachable from any of them, same as the three
# cases just above), so all five are registered UNGUARDED, never
# inside an if(UNIX)/if(WIN32) block, and each compiles its own .cpp a
# SECOND time directly into the test (none of these types has
# GLINTFX_API - GODS_LAWS.md GL-19, "nada e exportado" - so there is no
# hidden library symbol to link against, only source to recompile,
# same technique display_port_concept_test's own neighbors use above).
glintfx_add_test(window_state_test)
target_include_directories(window_state_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(window_state_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
)

# WL-SCALE / WIN-SCALE pure slice (TODO 3.33): the scale arithmetic of
# window_state, OS-agnostic, registered UNGUARDED (GL-04).
glintfx_add_test(window_scale_test)
target_include_directories(window_scale_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(window_scale_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
)

glintfx_add_test(utf8_validation_test)
target_include_directories(utf8_validation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# PUBLIC-UTF8-CHECK (W9): the public check glintfx::gltfx_utf8_is_valid / gltfx_utf8_validate,
# proved against the RFC 3629 table by an encoder written in the test.
glintfx_add_test(utf8_public_api_test)

# APP-MAIN 1 (w9 plan, criterion 10): the pure atoms that carry argv to the library as UTF-8.
# Both run on every platform; accented and non-system text ("acao" with cedilla, CJK) is checked
# here, on the machine where the suite runs.
glintfx_add_test(utf16_to_utf8_test)
target_include_directories(utf16_to_utf8_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(utf16_to_utf8_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/core/argument_list.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/utf16_to_utf8.cpp"
)

glintfx_add_test(argv_from_raw_test)
target_include_directories(argv_from_raw_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(argv_from_raw_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/core/argument_list.cpp"
)

glintfx_add_test(argument_list_zero_test)
target_include_directories(argument_list_zero_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(argument_list_zero_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/core/argument_list.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/utf16_to_utf8.cpp"
)

# Own binary: it overrides the global operator new to force a refusal (same technique as
# loop_open_alloc_failure_test), so it must not share a link with the rest of the suite.
glintfx_add_test(utf8_arguments_alloc_failure_test)
target_include_directories(utf8_arguments_alloc_failure_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(utf8_arguments_alloc_failure_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/core/argument_list.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/utf16_to_utf8.cpp"
)


# The Windows system command line exists only on Windows: this case is built there and nowhere
# else, so no placeholder case is registered on other platforms (GL-04 does not require one).
if(WIN32)
    glintfx_add_test(win32_command_line_argv_test)
    target_include_directories(win32_command_line_argv_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_command_line_argv_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/command_line_argv.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/argument_list.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/utf16_to_utf8.cpp"
    )

    # APP-MAIN refusal half (Linux twin: linux_argument_file_test). Same sources as the success
    # case above, because the seam lives in the same translation unit.
    glintfx_add_test(win32_command_line_refusal_test)
    target_include_directories(win32_command_line_refusal_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_command_line_refusal_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/command_line_argv.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/argument_list.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/utf16_to_utf8.cpp"
    )
endif()

glintfx_add_test(window_desc_validation_test)
target_include_directories(window_desc_validation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(window_desc_validation_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
)

# ERR-COPY-RED, T3 (TODO.md, ESCOPO.md Decisao 17, GODS_LAWS.md
# GL-09/GL-20/L-35): recompila window_desc_validation.cpp (sem
# GLINTFX_API, mesma tecnica de window_desc_validation_test acima) na
# MESMA TU do override de operator new deste teste, pra que o alocador
# armado alcance o sitio real - so' a copia de gltfx_err
# (GLINTFX_API, definida em err.cpp, dentro de glintfx::glintfx)
# cruza o boundary da biblioteca, e a interposicao de simbolo do
# Linux/ELF a alcanca do mesmo jeito que tests/err_context_test.cpp e
# tests/fixation_write_and_err_copy_oom_test.cpp ja' usam.
glintfx_add_test(err_copy_terminates_window_validation_test)
target_include_directories(err_copy_terminates_window_validation_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
)
target_sources(err_copy_terminates_window_validation_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
)

glintfx_add_test(seat_capabilities_test)
target_include_directories(seat_capabilities_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(seat_capabilities_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
)

# INPUT-SEQUENCE-CORE (ordem-nucleo.md, section 3 and E4): one contiguous block for the input
# atoms, right after seat_capabilities_test and outside any system conditional.
glintfx_add_test(physical_key_test)
glintfx_add_test(physical_key_name_test)
target_include_directories(physical_key_name_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
glintfx_add_test(input_event_layout_test)
glintfx_add_test(input_step_roster_test)
target_include_directories(input_step_roster_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
# The roster is not exported from the shared library (it is internal to the window system), so
# the test compiles its own source, as the Wayland pure tests do.
target_sources(input_step_roster_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_step_roster.cpp")
glintfx_add_test(input_open_loop_test)
target_include_directories(input_open_loop_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_include_directories(physical_key_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
glintfx_add_test(evdev_key_usage_test)
target_include_directories(evdev_key_usage_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(evdev_key_usage_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
)

# KEYMAP-LEX-TOKENS (GL-06): the pure lexer of the XKB keymap text. Compiles the .cpp in, because
# the lexer is internal and not exported from the library. No device and no window is touched.
glintfx_add_test(xkb_lexer_test)
target_include_directories(xkb_lexer_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(xkb_lexer_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/core/xkb_lexer.cpp"
)

# GP-EVDEV EV-2: the pure evdev decoder (SYN_DROPPED resync through an injected ioctl port, and
# absinfo normalisation). Compiles the .cpp in, like evdev_key_usage_test, because the decoder is
# internal and not exported from the library. No device, no ioctl, no window is touched.
glintfx_add_test(evdev_stream_test)
target_include_directories(evdev_stream_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(evdev_stream_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_stream.cpp"
)

# GP-EVDEV-HOSTIL: the pure read loop (partial reads, EINTR, EAGAIN, ENODEV as an event, EOF).
# No device is touched; the bytes come from a scripted read function.
glintfx_add_test(evdev_read_pump_test)
target_include_directories(evdev_read_pump_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(evdev_read_pump_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_stream.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_read_pump.cpp"
)

# GP-EVDEV-HOSTIL: the POSIX half (open flags, errno classification, fd ownership). UNIX only.
# It opens only this test source and reads from a pipe(); no device node is ever opened.
if(UNIX)
    glintfx_add_test(evdev_device_posix_test)
    target_include_directories(evdev_device_posix_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(evdev_device_posix_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_stream.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_read_pump.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_device_posix.cpp"
    )
endif()

# INPUT-EVENTS commit 5 (c5): the public facade of the input and the window link. The facade test
# reaches the internal input_impl.hpp, so it compiles the facade source in; the link test does the
# same for window_input_link. The outside-link test and the header hygiene test use only the
# installed library. window_input_facade_test opens a real window and is NOT registered here (it
# needs a compositor: it belongs to tests/container).
glintfx_add_test(input_facade_test)
target_include_directories(input_facade_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(input_facade_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_facade.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_step_roster.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/key_repeat_schedule.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/physical_key_name.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
)
target_compile_definitions(input_facade_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# INPUT-EVENTS commit 8 (c8): the walker's update test. It reaches the internal input layer, so it
# compiles the same input sources as input_facade_test. The walk itself is an example (examples/walk).
glintfx_add_test(walker_update_test)
target_include_directories(walker_update_test PRIVATE "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/examples")
target_sources(walker_update_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_facade.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_step_roster.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/key_repeat_schedule.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/physical_key_name.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
)
target_compile_definitions(walker_update_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# LOADING-SCREEN (APP-EXAMPLES, order of service L1): the loading rule of examples/loading_screen,
# pure and without a window. It links the library like the other unit tests; the example is the
# only consumer of loading_progress.hpp.
glintfx_add_test(loading_progress_test)

# EXAMPLE-HARNESS-EXIT-TEST (W9): the pure seam of examples/common/example_harness.hpp, the exit code
# of the examples (frame report to rc, and the --frames range), with no window. It reaches the harness
# header the way walker_update_test reaches examples/walk, so the test is multiplatform.
glintfx_add_test(example_harness_exit_test)
target_include_directories(example_harness_exit_test PRIVATE "${PROJECT_SOURCE_DIR}/examples")

glintfx_add_test(window_input_link_test)
target_include_directories(window_input_link_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
# join_roster_then_attach() joins and leaves a real roster, which the shared library does not
# export, so the test compiles the roster's source too.
target_sources(window_input_link_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/window/window_input_link.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_step_roster.cpp"
)

glintfx_add_test(input_api_links_from_outside_test)
glintfx_add_test(scan_code_key_usage_test)
target_include_directories(scan_code_key_usage_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(scan_code_key_usage_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
)
glintfx_add_test(pointer_button_number_test)
target_include_directories(pointer_button_number_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(pointer_button_number_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
)
glintfx_add_test(input_fact_test)
target_include_directories(input_fact_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
glintfx_add_test(held_inputs_test)
target_include_directories(held_inputs_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(held_inputs_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
)
glintfx_add_test(focus_transition_test)
target_include_directories(focus_transition_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(focus_transition_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
)
glintfx_add_test(motion_coalescer_test)
target_include_directories(motion_coalescer_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(motion_coalescer_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
)
glintfx_add_test(input_event_sequence_test)
target_include_directories(input_event_sequence_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(input_event_sequence_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
)
glintfx_add_test(key_repeat_schedule_test)
target_include_directories(key_repeat_schedule_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(key_repeat_schedule_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/key_repeat_schedule.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/physical_key_modifiers.hpp"
)
glintfx_add_test(input_target_table_test)
target_include_directories(input_target_table_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(input_target_table_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
)
glintfx_add_test(input_step_test)
target_include_directories(input_step_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(input_step_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
)

# C-OPT (docs/plano-w6b-placa-e-laco.md fatia 2a, GODS_LAWS.md GL-17/
# GL-19/GL-20/GL-26/GL-40): the append-only graphics-option registry
# (include/glintfx/platform/gl/gfx_option.hpp, gltfx_gfx_option and its
# four public discovery functions) and its two pure atoms - see each
# test file's own header comment. All three are OS-agnostic (no
# Wayland/Win32/EGL/WGL type reachable from any of them), registered
# UNGUARDED like window_state_test and its neighbors just above.
#
# gfx_option_registry_test only exercises the PUBLIC header (gfx_
# option_registry.cpp's own four GLINTFX_API functions are already
# linked in through glintfx::glintfx below) - no "${PROJECT_SOURCE_DIR}
# /src" include dir needed, same as gfui_node_state_test above needs
# none either.
glintfx_add_test(gfx_option_registry_test)

# gfx_option_validation_test and gfx_open_only_fixation_test recompile
# their own atom's .cpp a second time (neither carries GLINTFX_API -
# GODS_LAWS.md GL-19, "nada e exportado" - so there is no hidden library
# symbol to link against, only source to recompile, the same technique
# window_desc_validation_test above already uses). gfx_option_registry.
# hpp's own table and find_gfx_option_row() are `inline` - reachable
# from both without a third recompiled .cpp.
glintfx_add_test(gfx_option_validation_test)
target_include_directories(gfx_option_validation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfx_option_validation_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_option_validation.cpp"
)

glintfx_add_test(gfx_open_only_fixation_test)
target_include_directories(gfx_open_only_fixation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfx_open_only_fixation_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_open_only_fixation.cpp"
)

# FIX-OOM-B9 (conserto 19/09/2026, GODS_LAWS.md GL-17/GL-20/GL-22/GL-27):
# mecanismo dos dois sitios de familia B consertados nesta fatia
# (gl_context_facade.cpp's own open()/fix_now branch e gpu_enumeration_
# facade.cpp's own query()/ramo Windows) - ver o header comment do
# proprio arquivo de teste para o escopo declarado (nao chama open()/
# query() diretamente, nenhum dos dois e' alcancavel sem, respectivamente,
# um compositor Wayland real isolado em container ou uma maquina
# Windows). Recompila gfx_open_only_fixation.cpp pela mesma razao de
# gfx_open_only_fixation_test acima (sem GLINTFX_API); gltfx_err vem do
# glintfx::glintfx que glintfx_add_test() ja' linka.
glintfx_add_test(fixation_write_and_err_copy_oom_test)
target_include_directories(fixation_write_and_err_copy_oom_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(fixation_write_and_err_copy_oom_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_open_only_fixation.cpp"
)

# GL-CONTEXT (docs/plano-w6b-placa-e-laco.md fatia 2b, GODS_LAWS.md
# GL-17/GL-19/GL-20/GL-26/GL-40): the four OS-agnostic pure atoms this fatia
# adds on top of C-OPT above - the descriptor-shape validator, the GL
# 3.3-core version policy, the EGL-surface resize policy (D-W6b-5) and
# the GPU-kind storage atom (D-W6b-13) - plus a compile-only proof that
# gl_context_adapter_port (src/platform/port/) is genuinely satisfiable
# by a real type. None of the five reaches a Wayland/Win32/EGL/WGL
# type, so all five register UNGUARDED, exactly like the C-OPT trio
# just above.
glintfx_add_test(gl_context_desc_validation_test)
target_include_directories(gl_context_desc_validation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gl_context_desc_validation_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_context_desc_validation.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_option_validation.cpp"
)

glintfx_add_test(gl_version_policy_test)
target_include_directories(gl_version_policy_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gl_version_policy_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_version_policy.cpp"
)

glintfx_add_test(gl_surface_size_policy_test)
target_include_directories(gl_surface_size_policy_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gl_surface_size_policy_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_surface_size_policy.cpp"
)

# gpu_kind_state.hpp is entirely inline (no .cpp, same reasoning
# gfx_option_registry.hpp's own inline table needs none) - the public
# gpu.hpp it sits on top of is already linked in through
# glintfx::glintfx below.
glintfx_add_test(gpu_kind_state_test)
target_include_directories(gpu_kind_state_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

glintfx_add_test(gl_context_adapter_port_concept_test)
target_include_directories(gl_context_adapter_port_concept_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# Wayland-DOMAIN, not Wayland-ONLY (see this file's own header comment
# above global_catalog_test on the exact same distinction, and this
# file's own header comment for why guarding this one would repeat
# that fixed mistake): window_configure_sequence.{hpp,cpp} lives under
# src/platform/wayland/ because the xdg_toplevel_state numbers it
# translates are Wayland-domain knowledge, but the CODE ITSELF never
# includes a Wayland header or touches a Wayland type - registered
# unguarded so it runs, and proves the same behavior, on all five
# platforms.
glintfx_add_test(window_configure_sequence_test)
target_include_directories(window_configure_sequence_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(window_configure_sequence_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_configure_sequence.cpp"
)

# frame_callback_sequence.{hpp,cpp} (W-EGL, docs/plano-w6b-placa-e-
# laco.md fatia 3, D-W6b-6) is the SAME "Wayland-DOMAIN, not Wayland-
# ONLY" shape as window_configure_sequence just above: it lives under
# src/platform/wayland/ because wl_surface.frame is Wayland-domain
# knowledge, but the atom itself only ever sees a bool and a budget in
# milliseconds - no wl_callback, no EGLDisplay, no socket - so it
# registers unguarded and runs on all five platforms.
glintfx_add_test(frame_callback_sequence_test)
target_include_directories(frame_callback_sequence_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(frame_callback_sequence_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/wayland/frame_callback_sequence.cpp"
)

# frame_request_present.hpp and frame_callback_wait.hpp (WL-FRAME-ORDER-ARM-TEST, D-W8-226 and
# D-W8-227) are the same "Wayland-DOMAIN, not Wayland-ONLY" shape as frame_callback_sequence just
# above: templates over ports, with no wl_callback, no EGLDisplay and no socket, so both register
# unguarded and run on all systems.
glintfx_add_test(frame_request_present_test)
target_include_directories(frame_request_present_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(frame_request_present_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/wayland/frame_callback_sequence.cpp"
)
glintfx_add_test(frame_callback_wait_test)
target_include_directories(frame_callback_wait_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(frame_callback_wait_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/wayland/frame_callback_sequence.cpp"
)

# GL-GPU-KIND (docs/plano-w6b-fatias-5.md sec. 4.4; docs/plano-w6b-
# fatias-5b-revisao.md sec. 4.3, D-W6b-30/33/38): the SAME "domain, not
# only" shape as window_configure_sequence_test/frame_callback_
# sequence_test right above - drm_gpu_kind.cpp/egl_device_dedup.cpp
# live under src/platform/wayland/ because the KNOWLEDGE (DRM driver
# names, EGLDeviceEXT render nodes) is Wayland/Linux-domain, but
# neither .cpp reaches a Wayland or Linux header - both register
# unguarded and run on all five platforms.
glintfx_add_test(drm_gpu_kind_test)
target_include_directories(drm_gpu_kind_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(drm_gpu_kind_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/wayland/drm_gpu_kind.cpp"
)

# D-SRGB-1 (errata sec. 28): what the EGL adapter ASKS of EGL (the choose list without a colorspace, the window
# surface list with it), as pure functions over plain data. Linux only: the Win32 side gets
# its sRGB from the pixel format, a different mechanism (a permanent, declared asymmetry).
if(UNIX)
    glintfx_add_test(egl_config_attribs_test)
    target_include_directories(egl_config_attribs_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
endif()

# D-SRGB-2 (D-SRGB2-6, S1): the whole-token extension-list atom (src/platform/extension_token.hpp), header-only and
# free of any OS header, shared by the EGL and the WGL adapters. NO platform guard: it runs on every system.
glintfx_add_test(extension_token_test)
target_include_directories(extension_token_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# D-SRGB-2 (D-SRGB2-1/3, S2): the neutral decision of the open_only format options (src/platform/gl/gfx_format_decision.hpp),
# header-only, called by both adapters; the test enumerates its whole input space and runs on every system.
glintfx_add_test(gfx_format_decision_test)
target_include_directories(gfx_format_decision_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# D-SRGB-2 (D-SRGB2-7, S3): what a failed eglCreateWindowSurface WITH the sRGB colorspace means
# (src/platform/wayland/egl_srgb_surface.hpp, header-only). Linux only: it uses the EGL_BAD_* codes of <EGL/egl.h>.
if(UNIX)
    glintfx_add_test(egl_srgb_surface_test)
    target_include_directories(egl_srgb_surface_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
endif()

# D-SRGB-2 (D-SRGB2-9, S4/S5): the pure sRGB rule of the Windows side (src/platform/win32/wgl_srgb_pixel_format.hpp),
# header-only and free of any Windows header, read by the WGL loader and by the WGL adapter. NO platform guard: it
# runs on every system, like power_status_rule_test.
glintfx_add_test(wgl_srgb_pixel_format_test)
target_include_directories(wgl_srgb_pixel_format_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

glintfx_add_test(egl_device_dedup_test)
target_include_directories(egl_device_dedup_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(egl_device_dedup_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_dedup.cpp"
)

# GL-CTX-SHARED-EGLDISPLAY: who may terminate a shared EGLDisplay, as a pure atom with no EGL call. NO platform guard:
# it runs on every system.
glintfx_add_test(egl_display_use_count_test)
target_include_directories(egl_display_use_count_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# GL-GPU-KIND, vias 1/2 (docs/plano-w6b-fatias-5b-revisao.md sec.
# 1.5/3/4.2, D-W6b-38): OS-AGNOSTIC on purpose - they reason about an
# already-classified gltfx_gpu_kind enumeration (via 1) or a GL_NVX_
# gpu_memory_info reading off the current context (via 2), used by
# BOTH the Linux "nvidia-drm answers nothing" case and the Win32
# reserve for when DXCore itself does not answer IsIntegrated (D-W6b-
# 37 regra 4) - same reasoning src/platform/gl/CMakeLists.txt's own
# gl_context_facade.cpp comment already gives for living in gl/.
glintfx_add_test(gpu_kind_exclusion_test)
target_include_directories(gpu_kind_exclusion_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gpu_kind_exclusion_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
)

# GFX-PRESET (docs/plano-w6b-fatias-5.md sec. 5, docs/plano-w7d-adendo-revalidacao.md sec. 3.A, P1): the pure
# atoms of the preset, PLATFORM-AGNOSTIC like the sites they prove - they run on all five systems with no
# if(UNIX)/if(WIN32) guard. EACH test compiles the .cpp it says it covers (target_sources), never a stand-in.
glintfx_add_test(gfx_preset_table_test)
target_include_directories(gfx_preset_table_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gfx_preset_table_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_preset_table.cpp"
)

glintfx_add_test(auto_preset_rule_test)
target_include_directories(auto_preset_rule_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(auto_preset_rule_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/auto_preset_rule.cpp"
)

glintfx_add_test(preset_expansion_test)
target_include_directories(preset_expansion_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(preset_expansion_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/preset_expansion.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_preset_table.cpp"
)

# GFX-PRESET P2: the pure atoms of the power source, PLATFORM-AGNOSTIC like the sites they prove (power_supply_rule.cpp
# and power_status_rule.cpp read plain data; only the two adapters that fill that data are one system each).
# power_supply_rule.cpp lives in src/platform/wayland/ because the knowledge is the Linux sysfs, but it is
# "Wayland-DOMAIN, not Wayland-ONLY" exactly like the five above: this target has no if(UNIX) guard and compiles it on
# every system, and .github/workflows/ci.yml lists it by name in $waylandDominioNaoSo (the Windows Lint gate).
glintfx_add_test(power_supply_rule_test)
target_include_directories(power_supply_rule_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(power_supply_rule_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/wayland/power_supply_rule.cpp"
)

glintfx_add_test(power_status_rule_test)
target_include_directories(power_status_rule_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(power_status_rule_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/win32/power_status_rule.cpp"
)

# The reader of /sys/class/power_supply is Linux-only, and its test builds a FAKE tree under the temporary
# directory (the real root is a literal only the adapter passes). The Windows reader (GetSystemPowerStatus)
# has no runtime test of its own here: the pure rule above is its twin (parity_exceptions.txt), and the
# real call runs on the CI's Windows runner.
if(UNIX)
    glintfx_add_test(power_source_adapter_test)
    target_include_directories(power_source_adapter_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(power_source_adapter_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/power_source_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/power_supply_rule.cpp"
    )
endif()

# GFX-POWER-SAVER P1 (D-WP1-0258): the pure header-only rules of the power-saver row. Both compile on all five systems
# (no if(UNIX) guard): the Linux text rule and the Windows status rule are plain data-to-value functions.
glintfx_add_test(power_profile_rule_test)
target_include_directories(power_profile_rule_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

glintfx_add_test(power_saver_status_rule_test)
target_include_directories(power_saver_status_rule_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

glintfx_add_test(power_saver_adapter_test)
target_include_directories(power_saver_adapter_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# R2D-BATCH (docs/plano-w7d.md sec. 4.3): the PURE atoms of src/draw2d/ - each test compiles the translation
# units it proves (they are not exported), the same shape the atoms of src/platform/gl/ use.
glintfx_add_test(quad_vertices_test)
target_include_directories(quad_vertices_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(quad_vertices_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

glintfx_add_test(draw_order_test)
target_include_directories(draw_order_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(draw_order_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/draw_order.cpp"
)

glintfx_add_test(triangle_batch_test)
target_include_directories(triangle_batch_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(triangle_batch_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_batch.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

# R2D-SPRITE-SHADE H3a: the stencil sequence of a batch (draw2d/shadow_group.hpp), on pure data.
glintfx_add_test(shadow_group_test)
target_include_directories(shadow_group_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(shadow_group_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/shadow_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_batch.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

glintfx_add_test(frame_report_tally_test)
target_include_directories(frame_report_tally_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(frame_report_tally_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_report_tally.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_2d_report.cpp"
)
# frame_2d_report.cpp DEFINES a GLINTFX_API symbol (gltfx_draw_2d_refusal_name) and this target recompiles it
# standalone: without GLINTFX_LIBRARY_STATIC_DEFINE, MSVC raises C4273 "inconsistent dll linkage" (a TU that
# both imports and defines the symbol) and /WX makes it an error - the same reason loop_hidden_test and
# win32_facade_pin_test define it (ACHADO C1 of check_win32_test_link.py).
target_compile_definitions(frame_report_tally_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# D-B7-1 (I4): which piece is refused, and why - a subject of its own, the cells moved from frame_report_tally_test.
glintfx_add_test(piece_refusal_test)
target_include_directories(piece_refusal_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(piece_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/piece_refusal.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_2d_report.cpp"
)
# frame_2d_report.cpp DEFINES a GLINTFX_API symbol (gltfx_draw_2d_refusal_name) and this target recompiles it
# standalone: without GLINTFX_LIBRARY_STATIC_DEFINE, MSVC raises C4273 "inconsistent dll linkage" (a TU that
# both imports and defines the symbol) and /WX makes it an error - the same reason loop_hidden_test and
# win32_facade_pin_test define it (ACHADO C1 of check_win32_test_link.py).
target_compile_definitions(piece_refusal_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# R2D-BATCH B4: the list of pieces held until a flush (paint order by layer, then submission) and the sRGB curve
# of the clear color, each a pure atom.
glintfx_add_test(piece_list_test)
target_include_directories(piece_list_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(piece_list_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_store.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/piece_list.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_stack.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_rect.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/draw_order.cpp"
)

# R2D-SHAPES S2b-0 (D-W8-367): o depósito de triângulos é um átomo próprio; a lista de peças guarda só a ordem.
glintfx_add_test(triangle_store_test)
target_include_directories(triangle_store_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(triangle_store_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_store.cpp"
    "${PROJECT_SOURCE_DIR}/tests/triangle_store_test.cpp"
)

# R2D-SHAPES S2b (docs/plano-fechamento-w8-r19.md, §3 S2b): a validação pura de uma chamada de triângulos.
glintfx_add_test(polygon_call_check_test)
target_include_directories(polygon_call_check_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_call_check_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_call_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_call_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_2d_report.cpp"
)

glintfx_add_test(triangle_list_check_test)
target_include_directories(triangle_list_check_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
# frame_2d_report.cpp DEFINES a GLINTFX_API symbol: the standalone build of this target needs the static define (as frame_report_tally_test does).
target_compile_definitions(triangle_list_check_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(triangle_list_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_list_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_2d_report.cpp"
    "${PROJECT_SOURCE_DIR}/tests/triangle_list_check_test.cpp"
)

# R2D-SHAPES S2b-fix1 (revisão N1 de 00cdbb4e, I-8): os vértices em pixel de uma chamada de triângulos, átomo
# próprio fora de renderer_2d_impl.
glintfx_add_test(triangle_pixel_vertices_test)
target_include_directories(triangle_pixel_vertices_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(triangle_pixel_vertices_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_pixel_vertices.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
    "${PROJECT_SOURCE_DIR}/tests/triangle_pixel_vertices_test.cpp"
)

# R2D-SHAPES S3, etapa A: the layout of core/segment.hpp, and the pure atoms of stroke_line(): the count of
# arc segments on the screen, the check of one call, the frame and the outline of the line, and the line as
# pixel triangles. No GL, no window.
glintfx_add_test(segment_test)

# S5-A-fix3 (D-W8-441, D-W8-443): the build rounds each floating-point operation as written;
# the test fails when a * b + c is fused into one multiply-add
# (cmake/GlintfxCompileOptions.cmake).
glintfx_add_test(fp_contract_test)

# S5-A-fix4 (D-W8-465, D-W8-466): the build refuses an MSVC older than Visual Studio 2022
# (cmake/GlintfxToolchainFloor.cmake). The same function the top CMakeLists.txt calls, run by
# script on both sides of the floor: 1929 (the last of Visual Studio 2019) must stop the configure,
# 1930 (the first of Visual Studio 2022) must not. WILL_FAIL alone would also pass on a broken
# script; the twin that must SUCCEED through the same script and module is what rules that out.
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(NAME msvc_floor_refuses_visual_studio_2019
    COMMAND "${CMAKE_COMMAND}" "-DGLINTFX_CMAKE_DIR=${PROJECT_SOURCE_DIR}/cmake"
            "-DMSVC_VERSION_UNDER_TEST=1929"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_floor_check.cmake")
set_tests_properties(msvc_floor_refuses_visual_studio_2019 PROPERTIES LABELS unit WILL_FAIL TRUE)
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(NAME msvc_floor_accepts_visual_studio_2022
    COMMAND "${CMAKE_COMMAND}" "-DGLINTFX_CMAKE_DIR=${PROJECT_SOURCE_DIR}/cmake"
            "-DMSVC_VERSION_UNDER_TEST=1930"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_floor_check.cmake")
set_tests_properties(msvc_floor_accepts_visual_studio_2022 PROPERTIES LABELS unit)
# S5-A-fix5 (D-W8-481): the floor's non-numeric branch, by its message. A value that is not a
# number must be refused SAYING so; without the MATCHES guard of GlintfxToolchainFloor.cmake, 'x'
# and '' would be accepted (S5-A-fix4 review, X2). Exit code and line through the house executor
# (D-W8-114: never PASS_REGULAR_EXPRESSION). The line is CMake's own wrapping of the FATAL_ERROR
# text, measured with CMake 4.3: two spaces of indent, broken after "Visual Studio".
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(NAME msvc_floor_refuses_a_version_that_is_not_a_number
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=1"
        "-DEXPECT_LINE=  glintfx: MSVC_VERSION 'x' is not a number, so the floor of Visual Studio"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_COMMAND}" "-DGLINTFX_CMAKE_DIR=${PROJECT_SOURCE_DIR}/cmake"
        "-DMSVC_VERSION_UNDER_TEST=x"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_floor_check.cmake")
set_tests_properties(msvc_floor_refuses_a_version_that_is_not_a_number PROPERTIES LABELS unit)
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(NAME msvc_floor_refuses_an_empty_version
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=1"
        "-DEXPECT_LINE=  glintfx: MSVC_VERSION '' is not a number, so the floor of Visual Studio"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_COMMAND}" "-DGLINTFX_CMAKE_DIR=${PROJECT_SOURCE_DIR}/cmake"
        "-DMSVC_VERSION_UNDER_TEST="
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_floor_check.cmake")
set_tests_properties(msvc_floor_refuses_an_empty_version PROPERTIES LABELS unit)
# S5-A-fix5 (D-W8-482): the CALL of the floor in the top-level CMakeLists.txt. Without MSVC
# nothing executes it (if(MSVC)), so this READS the file: the include, then the call under
# if(MSVC), each one as whole lines (a commented line does not count). DECLARED LIMIT: it proves
# the wiring is written, not that an MSVC configure refuses; no MSVC below the floor runs
# anywhere, the Windows CI's included (S5-A-fix4 review, X3 and X5).
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(NAME msvc_floor_is_wired_in_the_top_level_cmake
    COMMAND "${CMAKE_COMMAND}" "-DTOP_LEVEL_LISTS=${PROJECT_SOURCE_DIR}/CMakeLists.txt"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_floor_wiring_check.cmake")
set_tests_properties(msvc_floor_is_wired_in_the_top_level_cmake PROPERTIES LABELS unit)
# S5-A-fix6 (D-W8-517, D-W8-518): the two refusals of msvc_floor_wiring_check.cmake that no test had
# seen (S5-A-fix5 review, I-1: a search with no order, and a call with no if(MSVC), both passed the
# whole suite). One fixture per failure mode, the shape of CMake's own Tests/RunCMake (a case file,
# the expected exit code, the expected output): the call written before the include, and the call
# under a guard other than if(MSVC). Exit code 1 and the refusal line, whole, through the house
# executor (D-W8-114); the check keeps that line short enough that CMake does not wrap it.
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(NAME msvc_floor_wiring_refuses_the_call_before_the_include
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=1"
        "-DEXPECT_LINE=  msvc_floor_wiring_check: no call under if(MSVC) after the include"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_COMMAND}"
        "-DTOP_LEVEL_LISTS=${CMAKE_CURRENT_SOURCE_DIR}/tools/fixtures/msvc_floor_wiring/call_before_include.txt"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_floor_wiring_check.cmake")
set_tests_properties(msvc_floor_wiring_refuses_the_call_before_the_include PROPERTIES LABELS unit)
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(NAME msvc_floor_wiring_refuses_the_call_under_another_guard
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=1"
        "-DEXPECT_LINE=  msvc_floor_wiring_check: no call under if(MSVC) after the include"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_COMMAND}"
        "-DTOP_LEVEL_LISTS=${CMAKE_CURRENT_SOURCE_DIR}/tools/fixtures/msvc_floor_wiring/call_under_another_guard.txt"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_floor_wiring_check.cmake")
set_tests_properties(msvc_floor_wiring_refuses_the_call_under_another_guard PROPERTIES LABELS unit)
# S5-A-fix6 (D-W8-519): the SECOND line of the non-numeric refusal, which the two tests that check
# its first line leave open (S5-A-fix5 review, C-1: the floor's number in it could change unseen).
# The same wrapping by CMake as there: measured with CMake 4.3, and the first line passes on the
# CMake 4.1.6 of the Windows CI (run 38665857294).
# glintfx-blob: fora - script CMake, sem forma python/sh; coberto pelo ctest do preci
add_test(NAME msvc_floor_refusal_names_the_floor_it_cannot_check
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=1"
        "-DEXPECT_LINE=  2022 (1930) cannot be checked."
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_COMMAND}" "-DGLINTFX_CMAKE_DIR=${PROJECT_SOURCE_DIR}/cmake"
        "-DMSVC_VERSION_UNDER_TEST=x"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_floor_check.cmake")
set_tests_properties(msvc_floor_refusal_names_the_floor_it_cannot_check PROPERTIES LABELS unit)

glintfx_add_test(arc_segments_test)
target_include_directories(arc_segments_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(arc_segments_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_segments.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

# R2D-STROKE-PATH S1: the pure join atom (miter, bevel, round) of a polyline corner. No GL, no window.
glintfx_add_test(stroke_join_geometry_test)
target_include_directories(stroke_join_geometry_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(stroke_join_geometry_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_join_geometry.cpp"
)

glintfx_add_test(stroke_line_check_test)
target_include_directories(stroke_line_check_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(stroke_line_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_line_check.cpp"
)

# R2D-STROKE-PATH S2: the pure check of one stroke_path() call (rules 0 to 4, cto-stroke-s2.md section 2).
glintfx_add_test(stroke_path_check_test)
target_include_directories(stroke_path_check_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(stroke_path_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_path_check.cpp"
)

# R2D-EDGE-SMOOTHING E1: the inset and the fringe of one convex outline (auditoria §5a). No GL, no window.
glintfx_add_test(convex_inset_test)
target_include_directories(convex_inset_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(convex_inset_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/convex_inset.cpp"
)

glintfx_add_test(convex_fringe_test)
target_include_directories(convex_fringe_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(convex_fringe_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/convex_fringe.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/convex_inset.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

glintfx_add_test(stroke_geometry_test)
target_include_directories(stroke_geometry_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(stroke_geometry_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_segments.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

# R2D-SHAPES W9-B STROKE-FAN-ATOM: the two fans (polygon and rim) that the line, the ellipses and their outline share.
# No GL, no window.
glintfx_add_test(fan_indices_test)
target_include_directories(fan_indices_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(fan_indices_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/fan_indices.cpp"
)

glintfx_add_test(stroke_line_pixels_test)
target_include_directories(stroke_line_pixels_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(stroke_line_pixels_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_line_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_parameters.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_segments.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

target_sources(stroke_line_pixels_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/fan_indices.cpp")

# R2D-SHAPES S4, etapa A: the pure atoms of stroke_rect(): the check of one call, the two polygons of the
# outline and its triangles, and the outline as pixel triangles. No GL, no window.
glintfx_add_test(stroke_rect_check_test)
target_include_directories(stroke_rect_check_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(stroke_rect_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_check.cpp"
)

glintfx_add_test(stroke_rect_geometry_test)
target_include_directories(stroke_rect_geometry_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(stroke_rect_geometry_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

glintfx_add_test(stroke_rect_pixels_test)
target_include_directories(stroke_rect_pixels_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(stroke_rect_pixels_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

# R2D-SHAPES S5, etapa A (TODO.md ARC-VIEWPORT-TESSELLATION): where the segments of an arc on the screen begin and
# end, uniform up to 512 segments and cut by the surface above that. No GL, no window.
glintfx_add_test(arc_parameters_test)
target_include_directories(arc_parameters_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(arc_parameters_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_parameters.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_segments.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

# R2D-SHAPES S5, etapa B: the pure atoms of the ellipse: the check of one call, the two forms of an ellipse and the
# points of its curve by the angle of their normal, the triangles of a fan and of a ring, the band of a thick
# outline, and one call as pixel triangles. No GL, no window.
glintfx_add_test(ellipse_check_test)
target_include_directories(ellipse_check_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(ellipse_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_check.cpp"
)

glintfx_add_test(ellipse_frame_test)
target_include_directories(ellipse_frame_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(ellipse_frame_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_frame.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

glintfx_add_test(ellipse_triangles_test)
target_include_directories(ellipse_triangles_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(ellipse_triangles_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_triangles.cpp"
)

glintfx_add_test(ellipse_outline_test)
target_include_directories(ellipse_outline_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(ellipse_outline_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_outline.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_frame.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_parameters.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_segments.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)

target_sources(ellipse_outline_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/fan_indices.cpp")

glintfx_add_test(ellipse_pixels_test)
target_include_directories(ellipse_pixels_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(ellipse_pixels_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_outline.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_frame.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_parameters.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_segments.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)
target_sources(ellipse_pixels_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/fan_indices.cpp")

# R2D-TEXTURE T4b, etapa A: the pure atoms of the textured drawing: the weights that make a quadrilateral projective,
# where the corners read the texture (with the mirroring), and the checks of one call. No GL, no window.
glintfx_add_test(projective_quad_test)
target_include_directories(projective_quad_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(projective_quad_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/projective_quad.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/filtered_cross.cpp"
)
# R2D-TEXTURE T4b-A-fix4 (D-W8-551): the exact cross product the weights stand on is an atom of its own, with its
# own pure test.
glintfx_add_test(exact_cross_test)
target_include_directories(exact_cross_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(exact_cross_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
)
# R2D-TEXTURE T4b-A-FILTER (D-W8-637): the double-double filter in front of the exact cross product is an atom of
# its own, with its own pure test; exact_cross.cpp is the reference that test compares it with.
glintfx_add_test(filtered_cross_test)
target_include_directories(filtered_cross_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(filtered_cross_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/filtered_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
)

glintfx_add_test(texture_region_uv_test)
target_include_directories(texture_region_uv_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(texture_region_uv_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_uv.cpp"
)

glintfx_add_test(texture_region_check_test)
target_include_directories(texture_region_check_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(texture_region_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_check.cpp"
)

glintfx_add_test(gl_load_refusal_test)
target_include_directories(gl_load_refusal_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gl_load_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_load_refusal.cpp"
)

# R2D-TEXTURE T2a, etapa A: the pure check of a texture request (every refusal by name and in the published
# order), and one reduced mipmap level made on the CPU in linear light. No GL.
glintfx_add_test(texture_desc_validation_test)
target_include_directories(texture_desc_validation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(texture_desc_validation_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_request_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)

glintfx_add_test(mipmap_reduce_test)
target_include_directories(mipmap_reduce_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(mipmap_reduce_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)

# R2D-TEXTURE T2a, etapa B: the making and the release of the GL texture object against a FAKE context and a
# table of FAKE GL functions (the generated loader header and gl_abi.hpp, as renderer_2d_impl_test).
# R2D-TEXTURE T2a-fix1: the release of the GL texture object, apart from its making, against a FAKE context
# and two FAKE GL functions (the generated loader header and gl_abi.hpp, as texture_upload_test).
glintfx_add_test(texture_release_test)
add_dependencies(texture_release_test glintfx_gl_functions_generated)
target_include_directories(texture_release_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(texture_release_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_release.cpp"
)

# R2D-TEXTURE T3, etapa A: the queue of the textures a renderer holds for release (D-W8-288), against a FAKE
# context and a FAKE glDeleteTextures; the release itself is texture_release.cpp's.
glintfx_add_test(texture_release_queue_test)
add_dependencies(texture_release_queue_test glintfx_gl_functions_generated)
target_include_directories(texture_release_queue_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(texture_release_queue_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_release_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_release.cpp"
)

# R2D-TEXTURE T3, etapa B: the pure atoms of update_texture(): where each level lies in the one block of kept
# texels, the reduced texels a change touches and their recomputation alone, the ownership of the kept texels,
# and the check of one call. No GL.
glintfx_add_test(mipmap_chain_test)
target_include_directories(mipmap_chain_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(mipmap_chain_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_chain.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)

glintfx_add_test(mipmap_region_test)
target_include_directories(mipmap_region_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(mipmap_region_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)

glintfx_add_test(kept_texels_test)
target_include_directories(kept_texels_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(kept_texels_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
)

glintfx_add_test(texture_update_region_test)
add_dependencies(texture_update_region_test glintfx_gl_functions_generated)
target_include_directories(texture_update_region_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(texture_update_region_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)

glintfx_add_test(texture_upload_test)
add_dependencies(texture_upload_test glintfx_gl_functions_generated)
target_include_directories(texture_upload_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(texture_upload_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/own_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_request_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_zero_fill.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)

# R2D-TEXTURE T6B-OPEN-PEAK, passo 1: the cover of one texture level by rectangles written from a block of
# zeros (texture_zero_fill.hpp). The cover is pure; every rectangle is checked as a literal worked out by hand.
# Passo 2 adds the one GL piece, write_zero_fill(), so the test takes the generated loader header too.
glintfx_add_test(texture_zero_fill_test)
add_dependencies(texture_zero_fill_test glintfx_gl_functions_generated)
target_include_directories(texture_zero_fill_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(texture_zero_fill_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_zero_fill.cpp"
)

# R2D-TEXTURE T2b: the pure translation of a texture's filter and number of reduced levels into the four GL
# sampling parameters (texture_sampling.hpp), as a closed table. No GL; gl_abi.hpp gives the GL types.
# texture_upload_test (above) applies the table to the texture it makes, so it compiles the translation too.
glintfx_add_test(texture_sampling_test)
target_include_directories(texture_sampling_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
)
target_sources(texture_sampling_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_sampling.cpp"
)
target_sources(texture_upload_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_sampling.cpp"
)

glintfx_add_test(srgb_encoding_test)
target_include_directories(srgb_encoding_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(srgb_encoding_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)

# R2D-TEXTURE T1: the image view's conversion into stored texels (sRGB encoded, straight alpha),
# with the table of the T1 order checked by formula. Needs the encode curve of srgb_encoding.cpp.
glintfx_add_test(pixel_premultiply_test)
target_include_directories(pixel_premultiply_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(pixel_premultiply_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)

# R2D-IMAGE-RESOLVER R2b: the resolver installed in a renderer, asked directly (in this version no draw call asks it,
# D-W8-328): install and swap, a null function is "no owner", the context and the text reach the resolver untouched,
# the answer comes back unchanged, and a resolver that is not noexcept does not convert (static_assert matrix).
glintfx_add_test(image_resolution_test)
target_include_directories(image_resolution_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(image_resolution_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/image_resolution.cpp"
)

# R2D-BATCH B3b: the embedded drawing program against a table of FAKE GL functions. The test needs the
# generated loader header (gl_functions.hpp, build tree) and the hand-written gl_abi.hpp (src/render), and
# log_emit() from the library (exported, core/log/emit.hpp).
glintfx_add_test(embedded_program_test)
add_dependencies(embedded_program_test glintfx_gl_functions_generated)
target_include_directories(embedded_program_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(embedded_program_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/embedded_program.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_block_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_glsl.cpp"
)

# R2D-BATCH B3c: the contract of the GL state, and the vertex stream, each against a table of FAKE GL functions
# (the generated loader header and gl_abi.hpp as embedded_program_test; vertex_stream_test also needs log_emit()
# and the sink from the library).
glintfx_add_test(gl_state_contract_test)
add_dependencies(gl_state_contract_test glintfx_gl_functions_generated)
target_include_directories(gl_state_contract_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(gl_state_contract_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_state_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_stencil_contract.cpp"
)

glintfx_add_test(vertex_stream_test)
add_dependencies(vertex_stream_test glintfx_gl_functions_generated)
target_include_directories(vertex_stream_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(vertex_stream_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/vertex_stream.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_segment.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_buffer.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_stack.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_rect.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_batch.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
)
# R2D-SPRITE-SHADE H3b: draw_batch() gives each run the passes of the stencil atom (shadow_group.cpp), sets each pass in
# GL (gl_stencil_contract.cpp) and the program's discard of each pass (embedded_program.cpp).
target_sources(vertex_stream_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/shadow_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_stencil_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/embedded_program.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_block_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_glsl.cpp"
)

# R2D-SHAPES S5-C1 (D-W8-566): the one field of the renderer's descriptor that open() can refuse, checked by a pure
# predicate (header only), on every system.
glintfx_add_test(renderer_2d_desc_check_test)
target_include_directories(renderer_2d_desc_check_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# R2D-SPRITE-SHADE H3b-2 (D-W8-1328): whether the surface has stencil bits, asked of a table of FAKE GL functions.
glintfx_add_test(surface_stencil_test)
add_dependencies(surface_stencil_test glintfx_gl_functions_generated)
target_include_directories(surface_stencil_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(surface_stencil_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/surface_stencil.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/own_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
)

# R2D-BATCH B4: the frame machine behind the public handle, against a FAKE host and a table of FAKE GL functions.
glintfx_add_test(renderer_2d_impl_test)
add_dependencies(renderer_2d_impl_test glintfx_gl_functions_generated)
# R2D-IMAGE-RESOLVER R2b: renderer_2d_impl keeps the installed resolver (renderer_2d_impl_image_resolver.cpp and
# image_resolution.cpp).
target_sources(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_image_resolver.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/image_resolution.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_nine_patch.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_tiles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_check.cpp"
)
target_include_directories(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_pixel_vertices.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_list_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_store.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_frame_output.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_stack.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_rect.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_clip.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_polygon.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_call_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_triangulation.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/monotone_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone_regions.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_view.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/embedded_program.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_block_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_glsl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_state_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_stencil_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/vertex_stream.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_segment.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_buffer.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_batch.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/piece_list.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/draw_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_report_tally.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/piece_refusal.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_2d_report.cpp"
)
# frame_2d_report.cpp DEFINES a GLINTFX_API symbol (gltfx_draw_2d_refusal_name) and this target recompiles it
# standalone: without GLINTFX_LIBRARY_STATIC_DEFINE, MSVC raises C4273 "inconsistent dll linkage" (a TU that
# both imports and defines the symbol) and /WX makes it an error - the same reason loop_hidden_test and
# win32_facade_pin_test define it (ACHADO C1 of check_win32_test_link.py).
target_compile_definitions(renderer_2d_impl_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
# R2D-SHAPES S4, etapa B: stroke_rect() reaches the frame machine, so this target compiles the atoms of the outline.
target_sources(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_geometry.cpp"
)
# R2D-SHAPES S5-C1: fill_ellipse() and stroke_ellipse() reach the frame machine (renderer_2d_impl_ellipses.cpp), so
# this target compiles them and the atoms of the ellipse (S5-B).
target_sources(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_ellipses.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_outline.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_frame.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_parameters.cpp"
)
# R2D-SPRITE-SHADE H3b: fill_shadow() reaches the frame machine (renderer_2d_impl_shadows.cpp), and draw_batch() asks
# the atom of the stencil passes (shadow_group.cpp).
target_sources(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_shadows.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/shadow_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/surface_stencil.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/own_gl_errors.cpp"
)
# R2D-SHAPES S3, etapa B: stroke_line() reaches the frame machine, so this target compiles the atoms of the line.
target_sources(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_line_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_line_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_segments.cpp"
)

# R2D-SHAPES W9-B STROKE-FAN-ATOM: the line and the ellipses reach the two fans of fan_indices.hpp.
target_sources(renderer_2d_impl_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/fan_indices.cpp")

# R2D-TEXTURE T3, etapa A: the frame machine holds the textures destroyed while a frame is open and releases
# them when it ends (D-W8-288), so this target compiles the queue and the release.
target_sources(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_release_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_release.cpp"
)

# R2D-TEXTURE T3, etapa C: the writing of update_texture() against a FAKE context and FAKE GL, over textures
# made by the making on the same fake card.
glintfx_add_test(texture_update_test)
add_dependencies(texture_update_test glintfx_gl_functions_generated)
target_include_directories(texture_update_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(texture_update_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/own_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_kept.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_zero_fill.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_request_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_sampling.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_chain.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)
# R2D-TEXTURE T3-fix1: the kept texels of an updatable texture with reduced levels taking an update and giving it
# back (texture_update_kept.hpp). Pure: no GL, no texture record.
glintfx_add_test(texture_update_kept_test)
target_include_directories(texture_update_kept_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(texture_update_kept_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_kept.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_chain.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)

# R2D-TEXTURE T6-B1: the texture atlas (draw2d/texture_atlas.hpp). Its arithmetic (atlas_cell_test: the refusals of
# open(), the cell, and the bilinear rule of each level enumerated) and the texels of a cell (atlas_extrude_test),
# pure; and the atlas itself over a FAKE context and FAKE GL (texture_atlas_test), with the allocator's interior and
# the making and writing of a texture recompiled into it, as texture_update_test does.
glintfx_add_test(atlas_cell_test)
target_include_directories(atlas_cell_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(atlas_cell_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/atlas_cell.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_request_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)
glintfx_add_test(atlas_extrude_test)
target_include_directories(atlas_extrude_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(atlas_extrude_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/atlas_extrude.cpp")
glintfx_add_test(texture_atlas_test)
add_dependencies(texture_atlas_test glintfx_gl_functions_generated)
target_include_directories(texture_atlas_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(texture_atlas_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_atlas_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_atlas_cells.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/atlas_cell.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/atlas_extrude.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_allocator_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_slots.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_request_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/own_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_kept.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_zero_fill.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_request_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_sampling.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_chain.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)
# R2D-TEXTURE T6-B1-fix1: the public handle of the atlas (texture_atlas_facade.cpp) over a link seam: the handle's own
# two files, recompiled, and fakes of what they forward to, so that a move is counted without a window. The renderer
# and the interior are the fakes in the test. Defines GLINTFX_API symbols, hence the same define as renderer_2d_impl_test.
# renderer_2d_facade_refusal_test: the refusals of renderer_2d open() that come before anything is made, over a
# link seam: renderer_2d_facade.cpp is recompiled here, and everything it forwards to is a fake in the test.
glintfx_add_test(renderer_2d_facade_refusal_test)
add_dependencies(renderer_2d_facade_refusal_test glintfx_gl_functions_generated)
target_include_directories(renderer_2d_facade_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(renderer_2d_facade_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_facade.cpp"
)
target_compile_definitions(renderer_2d_facade_refusal_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# R2D-CLIP-RECT C3b: the clip calls through the PUBLIC handle gltfx_renderer_2d (renderer_2d_facade.cpp and
# renderer_2d_facade_clip.cpp, recompiled here) over the REAL frame machine (the sources of renderer_2d_impl_test)
# and a table of FAKE GL functions. Only the context chain and the loader are fakes. No window, no GL.
glintfx_add_test(renderer_2d_facade_clip_test)
add_dependencies(renderer_2d_facade_clip_test glintfx_gl_functions_generated)
target_include_directories(renderer_2d_facade_clip_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(renderer_2d_facade_clip_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_facade.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_facade_clip.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_image_resolver.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/image_resolution.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_nine_patch.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_tiles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/nine_patch_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_pixel_vertices.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_list_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_store.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_frame_output.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_stack.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_rect.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_clip.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_polygon.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_call_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_triangulation.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/monotone_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone_regions.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_view.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/embedded_program.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_block_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_glsl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_state_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_stencil_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/vertex_stream.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_segment.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_buffer.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_batch.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/piece_list.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/draw_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_report_tally.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/piece_refusal.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_2d_report.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_ellipses.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_outline.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_frame.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_parameters.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_shadows.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/shadow_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/surface_stencil.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/own_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_line_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_line_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_segments.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/fan_indices.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_release_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_release.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_kept.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_chain.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_textures.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_reader_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/projective_quad.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/filtered_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_uv.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/textured_quad_corners.cpp"
)
target_compile_definitions(renderer_2d_facade_clip_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

glintfx_add_test(texture_atlas_facade_test)
add_dependencies(texture_atlas_facade_test glintfx_gl_functions_generated)
target_include_directories(texture_atlas_facade_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(texture_atlas_facade_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_atlas_facade.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_2d_facade.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
)
target_compile_definitions(texture_atlas_facade_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# R2D-TEXTURE T3, etapa C: a texture record now owns its kept texels (kept_texels.hpp), so every target that makes
# or frees a record compiles their ownership; the making keeps them in one block (mipmap_chain.hpp); and the
# frame machine forwards update_texture() to its check and its writing.
target_sources(texture_upload_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_chain.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
)
target_sources(texture_release_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp")
target_sources(texture_release_queue_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp")
target_sources(texture_update_region_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp")
target_sources(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_kept.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_chain.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
)
# R2D-TEXTURE T4b-B1: draw_texture() and draw_texture_quad() reach the frame machine (renderer_2d_impl_textures.cpp),
# so this target compiles them and the pure atoms they ask (T4b-A).
target_sources(renderer_2d_impl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_textures.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_reader_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/projective_quad.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/filtered_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_uv.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_check.cpp"
)
# R2D-TEXTURE T4b-B1-fix1 (D-W8-506): where the corners of a textured quad read the texture is an atom of its own;
# the frame machine compiles it, and it has its own pure test.
target_sources(renderer_2d_impl_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/textured_quad_corners.cpp")
glintfx_add_test(textured_quad_corners_test)
target_include_directories(textured_quad_corners_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(textured_quad_corners_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/textured_quad_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/projective_quad.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/filtered_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_uv.cpp"
)

glintfx_add_test(memory_separation_kind_test)
target_include_directories(memory_separation_kind_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(memory_separation_kind_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/memory_separation_kind.cpp"
)

# CONSERTO (07/09/2026, GL-GPU-KIND, revisão adversarial da fatia 5b):
# a COSTURA entre kernel/DXCore -> via 1 -> via 2 (classify_current_
# gpu(), duplicada nos dois arquivos platform/{wayland,win32}/*_
# context_adapter.cpp) não tinha teste nenhum - gpu_kind_seam.hpp/.cpp's
# own header comment has the full account, RED literal included.
# Depende de gpu_kind_exclusion.cpp (via 1) pela mesma razão que
# gpu_kind_seam.cpp já depende dele em src/platform/gl/CMakeLists.txt.
glintfx_add_test(gpu_kind_seam_test)
target_include_directories(gpu_kind_seam_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gpu_kind_seam_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_seam.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
)

# NOEXCEPT-ALLOC-B8 fatia F3 (/var/tmp/glintfx-plan/plano-conserto-
# noexcept.md sec. "F3", ESCOPO.md Decisao 10): proves, with the
# global allocator armed, that resolve_kernel_and_exclusion() (the
# real SITE, not just the atom) no longer allocates anything along
# the exclusion path, and that the consumer's process survives an
# armed allocation failure where it used to die (std::terminate()).
# PLATFORM-AGNOSTIC like the site it proves - runs on all five
# systems, with no if(UNIX)/if(WIN32) guard, the same shape as
# gpu_kind_exclusion_test/gpu_kind_seam_test above.
glintfx_add_test(gpu_kind_exclusion_no_alloc_test)
target_include_directories(gpu_kind_exclusion_no_alloc_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gpu_kind_exclusion_no_alloc_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_seam.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
)

# CONSERTO (06/09/2026, GL-GPU-KIND, achado do team-lead medido dentro
# do container real: um driver que responde "GL_NVX_gpu_memory_info
# suportada" mas escreve memoria nao inicializada de volta) -
# read_gl_memory_facts.cpp's own header comment has the full account.
glintfx_add_test(gl_memory_facts_test)
target_include_directories(gl_memory_facts_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(gl_memory_facts_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_memory_facts.cpp"
)

# GL-GPU-KIND, Windows (docs/plano-w6b-fatias-5b-revisao.md sec.
# 3/4.1/4.3, D-W6b-37): Win32-DOMAIN, not Win32-ONLY - the SAME shape
# as drm_gpu_kind_test above, mirrored for the DXCore side: neither
# dxcore_adapter_match.cpp nor dxcore_gpu_kind.cpp reaches a Win32 or
# COM header, so both register unguarded and run on all five
# platforms.
glintfx_add_test(dxcore_adapter_match_test)
target_include_directories(dxcore_adapter_match_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(dxcore_adapter_match_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_adapter_match.cpp"
)

glintfx_add_test(dxcore_gpu_kind_test)
target_include_directories(dxcore_gpu_kind_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(dxcore_gpu_kind_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_gpu_kind.cpp"
)

# LOOP-RUN fatia 6a (docs/plano-w6b-fatias-6-8.md sec. 8.1, GODS_LAWS.md
# GL-17/GL-19/GL-20/GL-40): three pure atoms under src/platform/loop/, none
# reaching an operating-system header - the same "no #if anywhere in
# it, GODS_LAWS.md GL-04 applied to a value type" shape window_state_
# test.cpp already gives one directory over - so all three register
# unguarded and run on all five platforms, exactly like frame_callback_
# sequence_test just above.
glintfx_add_test(frame_tick_state_test)
target_include_directories(frame_tick_state_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(frame_tick_state_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/loop/frame_tick_state.cpp"
)

glintfx_add_test(frame_cap_schedule_test)
target_include_directories(frame_cap_schedule_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(frame_cap_schedule_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/loop/frame_cap_schedule.cpp"
)

glintfx_add_test(loop_callbacks_validation_test)
target_include_directories(loop_callbacks_validation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(loop_callbacks_validation_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/loop/loop_callbacks_validation.cpp"
)

# loop_callbacks_type_test - LOOP-CALLBACK-THROW (TODO.md, docs/plano-
# loop-callbacks.md sec. 3.1/5.1): pure header test, no .cpp
# dependency - every check is a static_assert against
# include/glintfx/platform/loop/loop.hpp's own function-pointer types,
# nothing this test needs from src/.
glintfx_add_test(loop_callbacks_type_test)

# loop_bind_test - LOOP-CALLBACK-BIND (S1c, docs/plano-loop-callbacks.md
# sec. 3.3/S1c): platform/loop/loop_bind.hpp is entirely
# inline/template (nothing here reaches an operating-system header,
# the same shape loop_callbacks_type_test.cpp right above already
# uses), so this registers unguarded, on all five platforms.
# loop_bind_alloc_probe.cpp is a SEPARATE translation unit ON PURPOSE
# (loop_bind_alloc_probe.hpp's own top comment: the allocation-counting
# case needs a genuine cross-TU boundary the optimizer cannot see
# through, measured necessary after a same-TU version had its
# allocation silently elided).
glintfx_add_test(loop_bind_test)
target_sources(loop_bind_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/loop_bind_alloc_probe.cpp"
)

# loop_context_mark_test - LOOP-CONTEXT-MARK (S1d, docs/plano-loop-
# callbacks.md sec. 3.4/S1d): platform/loop/loop_context_mark.hpp and the
# camada-4 hook inside loop_bind.hpp's own thunks are both entirely
# inline/template - registers unguarded, on all five platforms, the
# same shape loop_bind_test right above already uses. The debug-only
# guard actually FIRING against a genuinely dead object is proved
# separately, in a real subprocess, by loop_mark_precondition_test
# below (this in-process suite never touches an object across its own
# lifetime end - see that test's own top comment for why).
glintfx_add_test(loop_context_mark_test)

# alloc_counter_classify_test - CONTAINER-LEAK-COUNTER sub-fatia S1
# (/var/tmp/glintfx-plan/leak-counter.md sec. 5, GODS_LAWS.md GL-04/
# GL-07/GL-17/GL-20): o classificador PURO que decide, por aritmetica de
# intervalo de enderecos (sem backtrace()/dl_iterate_phdr/estado), se
# um quadro de pilha de alocacao e "nosso" ou "de terceiro" - o atomo
# que o gancho de S2 vai usar dentro do container. Testado aqui, fora
# de qualquer container, porque nao toca nada de sistema: registra
# unguarded, nas cinco plataformas, igual a loop_bind_test acima.
# alloc_counter_classify.cpp mora em tests/container/ (onde o gancho
# de S2 vai nascer ao lado dele) e nao em tests/ direto, mas tests/ ja
# e include path publico de glintfx_test_harness (topo deste arquivo),
# entao nenhum target_include_directories extra e preciso.
glintfx_add_test(alloc_counter_classify_test)
target_sources(alloc_counter_classify_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/container/alloc_counter_classify.cpp"
)

# loop_open_alloc_failure_test - LOOP-RUN fatia 6b (docs/plano-w6b-
# fatias-6-8.md sec. 8.3, F17, GODS_LAWS.md GL-20/GL-22/GL-27): recompiles
# loop_impl.cpp a SECOND time, straight into this test binary - the
# SAME "no GLINTFX_API, no DLL boundary to cross" technique gfx_open_
# only_fixation_test above already uses (that target's own comment) -
# so this test's own TU-local operator new/new(nothrow) overrides are
# sufficient on every platform, Windows/SHARED included, with no win_
# dll_alloc_hook.hpp companion needed (loop_open_alloc_failure_test.cpp's
# own header comment gives the full reasoning). Registers unguarded,
# same as frame_tick_state_test/frame_cap_schedule_test/loop_callbacks_
# validation_test right above: allocate_loop_impl() touches no
# operating-system header (loop_impl.hpp's own header comment).
glintfx_add_test(loop_open_alloc_failure_test)
target_include_directories(loop_open_alloc_failure_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(loop_open_alloc_failure_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/loop/loop_impl.cpp"
)

# owned_loop_context_test - LOOP-CONTEXT-OWNERSHIP (S1b, docs/plano-
# loop-callbacks.md sec. S1b): pure header test, no .cpp
# dependency - platform::owned_loop_context (owned_loop_context.hpp) is
# entirely inline, and this file's own cases only ever call
# function pointers this TU itself declares - nothing from src/.
glintfx_add_test(owned_loop_context_test)
target_include_directories(owned_loop_context_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# store_loop_callbacks_test - LOOP-CONTEXT-OWNERSHIP (S1b): the SAME
# "no GLINTFX_API, no DLL boundary, allocate_loop_impl() touches no
# operating-system header" shape loop_open_alloc_failure_test above
# already uses - recompiles loop_impl.cpp (for allocate_loop_impl()),
# store_loop_callbacks.cpp (the function under test) and loop_
# callbacks_validation.cpp (store_loop_callbacks() calls it) straight
# into this test binary. Registers unguarded, same reasoning as every
# other SO-free test in this file.
glintfx_add_test(store_loop_callbacks_test)
target_include_directories(store_loop_callbacks_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(store_loop_callbacks_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/loop/loop_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/loop/store_loop_callbacks.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/loop/loop_callbacks_validation.cpp"
)

# loop_engine_test - LOOP-RUN (cobertura), S2 (docs/plano-loop-callbacks.md
# sec. S2.2/S2.4, GODS_LAWS.md GL-17/GL-19/GL-20/GL-40), plus
# LOOP-CONTEXT-OWNERSHIP's own T13..T16 (S1b, sec. S1b): the motor
# extraido de loop_facade.cpp (loop_engine.hpp), exercitado com os
# doubles de tests/fake/fake_loop_ports.hpp mais o platform::window_
# state REAL (S2-F3) - nenhum dos dois toca o sistema operacional
# (S2-F11), a mesma forma de frame_tick_state_test/frame_cap_schedule_
# test/loop_callbacks_validation_test acima: registra sem guarda de
# plataforma, recompila os atomos reais que o motor consome (nunca os
# dublados) direto no binario do teste. loop_impl.cpp/store_loop_
# callbacks.cpp entram com S1b (T15/T16 precisam de allocate_loop_impl()
# e de store_loop_callbacks() reais, a mesma tecnica de store_loop_
# callbacks_test acima).
glintfx_add_test(loop_engine_test)
target_include_directories(loop_engine_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(loop_engine_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/platform/loop/frame_tick_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/loop/frame_cap_schedule.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/loop/loop_callbacks_validation.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/loop/loop_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/loop/store_loop_callbacks.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
)

# app_run_test - APP-RUN, parte 1 (criteria 1, 2, 3, 6, 14, 15 and 16 of the run's contract):
# the pure engine app_run_engine() over scripted doubles, no window and no operating system. Compiles
# app_impl.cpp directly, the same way loop_engine_test compiles its own motor's atoms.
glintfx_add_test(app_run_test)
target_include_directories(app_run_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(app_run_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/app/app_impl.cpp"
)
# Criterion 16 reads this test's own source file back. The path is absolute, set here, because the
# compiler's __FILE__ is relative to the directory it ran in, and ctest runs the binary from another.
target_compile_definitions(app_run_test PRIVATE
    "GLINTFX_APP_RUN_TEST_SOURCE=\"${CMAKE_CURRENT_SOURCE_DIR}/app_run_test.cpp\"")
# app_impl.cpp defines gltfx_app members that the public header marks with GLINTFX_API. Compiled
# straight into this test, without the static define, MSVC raises C4273 "inconsistent dll linkage"
# (CI #98), and /WX turns it into an error. Same define the other tests that compile src/ use.
target_compile_definitions(app_run_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# Wayland-only from here down: the real adapter case.
if(UNIX)
    # wayland_display_adapter has no GLINTFX_API (deliberately - GODS_
    # LAWS.md GL-19/ARCH-PORTS, "nada e exportado"), so glintfx.so's own
    # -fvisibility=hidden (cmake/GlintfxLibrary.cmake) never puts its
    # methods in the dynamic symbol table. This test compiles display_
    # adapter.cpp a SECOND time, directly into its own object set - the
    # SAME technique gfss_color_parse_test/wl_proto_link_test above
    # already use for a symbol with no GLINTFX_API - rather than trying
    # (and failing) to link the .so's own hidden copy.
    glintfx_add_test(display_connect_failure_test)
    target_include_directories(display_connect_failure_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src"
        ${GlintfxWaylandClient_INCLUDE_DIRS}
    )
    target_sources(display_connect_failure_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        # WL-DISPLAY fatia B: display_adapter.cpp now calls into
        # global_catalog's own member functions from its registry
        # listener - this second compile of display_adapter.cpp needs
        # global_catalog.cpp linked alongside it for the same reason
        # global_catalog_test above compiles it a second time itself
        # (glintfx.so's hidden visibility, see this block's own header
        # comment).
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        # GL-CONTEXT fatia 5 (D-W6b-28): display_adapter.cpp's own
        # calls now resolve to connection_failure.cpp's own build_
        # connection_failure(), extracted out of this file - the same
        # "second compile needs every callee linked alongside it"
        # reasoning global_catalog.cpp's own line above already gives.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        # INBOX (drenagem 06/09/2026): display_adapter.cpp's own
        # flush_with_retry() now calls bounded_output_wait.cpp's own
        # wait_for_writable_until() - the SAME "second compile needs
        # every callee linked alongside it" reasoning this block's own
        # header comment already gives for connection_failure.cpp
        # right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        # LOOP-RUN fatia 7, conserto pos-revisao (D-W6b-57, 07/09/2026):
        # flush_with_retry() now also calls flush_retry_policy.cpp's
        # own flush_wait_lets_read_decide() - the SAME "second compile
        # needs every callee linked alongside it" reasoning as bounded_
        # output_wait.cpp right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
    )
    # wayland-client itself, resolved by the SAME plain pkg-config
    # variables glintfx_add_wayland_xdg_shell_binding() (cmake/
    # GlintfxWaylandProtocols.cmake) uses for glintfx_library - not that
    # function itself, which also pulls in the xdg-shell PROTOCOL
    # binding this test does not need. GlintfxWaylandClient_* were set
    # once, at include(GlintfxWaylandProtocols) time in the ROOT
    # CMakeLists.txt (before add_subdirectory(tests)), and are ordinary
    # variables, inherited into this directory's scope like any other.
    target_link_directories(display_connect_failure_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(display_connect_failure_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(display_connect_failure_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-WINDOW fatia W-A (docs/plano-w6a-janela.md fatia 3, plano W5
    # sec. 1.2): wayland_display_adapter::bind()'s own refusal path on
    # an adapter never opened - same second-compile technique as
    # display_connect_failure_test right above it (glintfx.so's hidden
    # visibility, this block's own header comment).
    glintfx_add_test(display_bind_refusal_test)
    target_include_directories(display_bind_refusal_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src"
        ${GlintfxWaylandClient_INCLUDE_DIRS}
    )
    target_sources(display_bind_refusal_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        # INBOX (drenagem 06/09/2026): display_adapter.cpp's own
        # flush_with_retry() now calls bounded_output_wait.cpp's own
        # wait_for_writable_until() - the SAME "second compile needs
        # every callee linked alongside it" reasoning this block's own
        # header comment already gives for connection_failure.cpp
        # right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        # LOOP-RUN fatia 7, conserto pos-revisao (D-W6b-57, 07/09/2026):
        # flush_with_retry() now also calls flush_retry_policy.cpp's
        # own flush_wait_lets_read_decide() - the SAME "second compile
        # needs every callee linked alongside it" reasoning as bounded_
        # output_wait.cpp right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
    )
    target_link_directories(display_bind_refusal_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(display_bind_refusal_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(display_bind_refusal_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # GL-CONTEXT fatia 1 (docs/plano-w6b-placa-e-laco.md, G-1): the
    # raw wl_display* accessor the EGL probe needs - same second-
    # compile technique as display_bind_refusal_test right above it
    # (glintfx.so's hidden visibility, this block's own header
    # comment). No compositor reachable from this TU (see the test
    # file's own header comment).
    glintfx_add_test(display_native_display_test)
    target_include_directories(display_native_display_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src"
        ${GlintfxWaylandClient_INCLUDE_DIRS}
    )
    target_sources(display_native_display_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        # INBOX (drenagem 06/09/2026): display_adapter.cpp's own
        # flush_with_retry() now calls bounded_output_wait.cpp's own
        # wait_for_writable_until() - the SAME "second compile needs
        # every callee linked alongside it" reasoning this block's own
        # header comment already gives for connection_failure.cpp
        # right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        # LOOP-RUN fatia 7, conserto pos-revisao (D-W6b-57, 07/09/2026):
        # flush_with_retry() now also calls flush_retry_policy.cpp's
        # own flush_wait_lets_read_decide() - the SAME "second compile
        # needs every callee linked alongside it" reasoning as bounded_
        # output_wait.cpp right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
    )
    target_link_directories(display_native_display_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(display_native_display_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(display_native_display_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-WINDOW fatia W-B (docs/plano-w6a-janela.md fatia 5): the pure
    # half of "does this compositor announce what a shell needs" -
    # check_shell_requirements() against a global_catalog built by
    # hand, no compositor, no wayland-client link required at all (no
    # Wayland type is reachable from shell_requirements.{hpp,cpp} -
    # see that header's own comment). The real bind() against a live
    # compositor is fatia 5's own shell_smoke, inside the container
    # (GODS_LAWS.md GL-09) - if(UNIX)-guarded here (not registered
    # unguarded like global_catalog_test/window_configure_sequence_
    # test above) because its Windows-side twin is a DIFFERENT
    # mechanism entirely (win32_display_connect_test, the window-class
    # factory accepting registration), an ALIAS in
    # tests/parity_aliases.txt, not the same code running on both
    # platforms.
    glintfx_add_test(shell_requirements_test)
    target_include_directories(shell_requirements_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(shell_requirements_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_requirements.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
    )

    # WL-WINDOW fatia W-E (docs/plano-w6a-janela.md fatia 8): the pure-
    # listener half of wayland_window_adapter - every callback exercised
    # DIRECTLY with a null proxy (this fatia's own briefing: "callbacks
    # com proxy nulo"), never a real wl_surface/xdg_surface/xdg_toplevel
    # request - configure translation (window_configure_sequence.hpp),
    # the buffer-scale factor feeding window_state::apply_buffer_scale(),
    # and the close latch are all PURE reads/writes of window_state, the
    # same property the callback declarations' own header comments
    # already document. open()/wait_first_configure() themselves (the
    # paths that DO call into a live compositor) are proven for real by
    # window_smoke, inside the container (GODS_LAWS.md GL-09), via P-0's
    # own inventory - never by this target.
    #
    # display_adapter.cpp/global_catalog.cpp are linked here ONLY
    # because window_adapter.cpp's own open()/wait_first_configure()
    # (compiled into this SAME translation unit, whether or not this
    # test ever calls them) reference wayland_display_adapter::
    # roundtrip() - the same "the whole .cpp is one link unit" reasoning
    # display_bind_refusal_test's own block above already relies on.
    # wayland_shell_adapter's own is_open()/compositor()/shell() are all
    # inline in shell_adapter.hpp (no out-of-line symbol to resolve), so
    # shell_adapter.cpp/shell_requirements.cpp are deliberately absent
    # from this list.
    glintfx_add_test(window_adapter_listener_test)
    target_include_directories(window_adapter_listener_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(window_adapter_listener_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_configure_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        # INBOX (drenagem 06/09/2026): display_adapter.cpp's own
        # flush_with_retry() now calls bounded_output_wait.cpp's own
        # wait_for_writable_until() - the SAME "second compile needs
        # every callee linked alongside it" reasoning this block's own
        # header comment already gives for connection_failure.cpp
        # right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        # LOOP-RUN fatia 7, conserto pos-revisao (D-W6b-57, 07/09/2026):
        # flush_with_retry() now also calls flush_retry_policy.cpp's
        # own flush_wait_lets_read_decide() - the SAME "second compile
        # needs every callee linked alongside it" reasoning as bounded_
        # output_wait.cpp right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    glintfx_add_wayland_xdg_shell_binding(window_adapter_listener_test)

    # NOEXCEPT-ALLOC-B8 fatia F1 (/var/tmp/glintfx-plan/plano-conserto-
    # noexcept.md sec. "F1", GODS_LAWS.md GL-04/GL-09/GL-19/GL-20/GL-22):
    # wayland_egl_context_adapter::proc_address() (egl_context_adapter.
    # cpp) under a forced allocation failure - see gl_proc_address_
    # oom_test.cpp's own header comment for why NO live compositor is
    # needed (eglGetProcAddress() is display-independent, and this
    # adapter is never open()'d). Second-compile technique, same shape
    # window_adapter_listener_test above already uses (glintfx.so's own
    # -fvisibility=hidden). The file list is egl_context_adapter.cpp's
    # OWN transitive callee set (its own #include list plus what those
    # headers' matching .cpp files need in turn) - "the whole .cpp is
    # one link unit" reasoning, same as every other second-compile
    # target in this if(UNIX) block. No facade layer here (gl_context_
    # facade.cpp and friends): this test never goes through the public
    # gltfx_gl_context surface, only the concrete adapter directly.
    glintfx_add_test(gl_proc_address_oom_test)
    target_include_directories(gl_proc_address_oom_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(gl_proc_address_oom_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_context_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_configure_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_requirements.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/frame_callback_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drm_gpu_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_dedup.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_query.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drm_device_facts.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_enumeration.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_seam.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_report.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_memory_facts.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/memory_separation_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_version_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_surface_size_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    glintfx_add_wayland_xdg_shell_binding(gl_proc_address_oom_test)
    glintfx_add_egl(gl_proc_address_oom_test)

    # incoming_poll_wiring_test - CONT-WARMUP C-6, EMENDA (ordem do
    # team-lead sobre o residual declarado da primeira rodada de C-6,
    # GODS_LAWS.md GL-12/GL-17/GL-20/GL-27): chama wait_for_incoming_data()
    # (display_adapter.cpp) e poll_and_dispatch_with_budget() (egl_
    # context_adapter.cpp) REAIS, com um `::poll()` fabricado (a
    # costura poll_impl, incoming_poll_syscall.hpp) devolvendo cada
    # desfecho - fecha o buraco que so' testar o atomo extraido
    # (incoming_poll_reaction_test acima) deixava: o mutante "o ponto
    # de uso inverte ou ignora o resultado" agora tem uma prova de
    # execucao dedicada. MESMA lista de fontes de gl_proc_address_oom_
    # test acima (egl_context_adapter.cpp e' uma translation unit so',
    # precisa do proprio conjunto transitivo de callees inteiro) -
    # nenhum compositor, nenhuma janela real: wl_display_connect_to_fd()
    # sobre um socketpair() da as duas funcoes um wl_display* valido
    # sem I/O de rede (ver o cabecalho do .cpp para o raciocinio
    # completo e o risco de travamento que o desenho evita).
    glintfx_add_test(incoming_poll_wiring_test)
    target_include_directories(incoming_poll_wiring_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(incoming_poll_wiring_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_context_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_configure_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_requirements.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/frame_callback_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drm_gpu_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_dedup.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_query.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drm_device_facts.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_enumeration.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_seam.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_report.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_memory_facts.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/memory_separation_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_version_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_surface_size_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    glintfx_add_wayland_xdg_shell_binding(incoming_poll_wiring_test)
    glintfx_add_egl(incoming_poll_wiring_test)

    # EGL-DEAD-DISPLAY-GUARD S1 (docs/plano-egl-dead-display-guard.md
    # sec. 3, D-S2): hermético, mesma família de incoming_poll_wiring_
    # test logo acima - socketpair() + wl_display_connect_to_fd() real,
    # sem compositor e sem container (GODS_LAWS.md GL-09). Precisa da
    # MESMA árvore de fontes que incoming_poll_wiring_test (poll_and_
    # dispatch_with_budget() vive em egl_context_adapter.cpp e arrasta
    # o resto), porque o segundo caso deste alvo escreve um evento
    # wl_display.error de verdade e despacha por ela antes de conferir
    # connection_failure_if_dead().
    # egl_present_wiring_test - WL-FRAME-ORDER-ARM-TEST-fix1 (D-W8-F11): the binding of the
    # presentation ports to the wire (egl_present_wire.hpp), with every system call scripted.
    # The SAME source tree as incoming_poll_wiring_test above (the real_* calls live in
    # egl_context_adapter.cpp, which drags the rest), read from that target instead of copied a
    # fourth time (GODS_LAWS.md L-33): its own test file is filtered out.
    glintfx_add_test(egl_present_wiring_test)
    target_include_directories(egl_present_wiring_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    get_target_property(_glintfx_egl_wire_sources incoming_poll_wiring_test SOURCES)
    list(FILTER _glintfx_egl_wire_sources EXCLUDE REGEX "incoming_poll_wiring_test\\.cpp$")
    target_sources(egl_present_wiring_test PRIVATE ${_glintfx_egl_wire_sources})
    glintfx_add_wayland_xdg_shell_binding(egl_present_wiring_test)
    glintfx_add_egl(egl_present_wiring_test)

    # WL-REAL-PORTS-UNIT-PROOF R1 (.trabalho/w9b/ordem-wl-real-ports-r1.md): the real_* wire
    # bodies against the fake compositor of tests/wayland_fake/, over a socketpair() and
    # wl_display_connect_to_fd(). Same hermetic source tree as incoming_poll_wiring_test, read
    # from that target (its own test file filtered out). EGL is linked and never called: the
    # egl_context_adapter.cpp sources drag it in; a case that calls EGL belongs to R2.
    glintfx_add_test(wl_real_ports_test)
    target_include_directories(wl_real_ports_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    get_target_property(_glintfx_wl_real_ports_sources incoming_poll_wiring_test SOURCES)
    list(FILTER _glintfx_wl_real_ports_sources EXCLUDE REGEX "incoming_poll_wiring_test\\.cpp$")
    target_sources(wl_real_ports_test PRIVATE ${_glintfx_wl_real_ports_sources}
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp")
    glintfx_add_wayland_xdg_shell_binding(wl_real_ports_test)
    glintfx_add_egl(wl_real_ports_test)

    # WL-REAL-PORTS-UNIT-PROOF R2: the EGL fixture, run only inside the container B (GL-09). It is an
    # executable with no add_test: nothing runs on the computer through ctest (GODS_LAWS.md L-50).
    # Same sources as the R1 test above, read from that target, with its own main.
    add_executable(wl_real_ports_egl_fixture
        "${PROJECT_SOURCE_DIR}/tests/wl_real_ports_egl_fixture.cpp")
    glintfx_apply_compile_options(wl_real_ports_egl_fixture)
    target_link_libraries(wl_real_ports_egl_fixture PRIVATE glintfx::glintfx)
    target_include_directories(wl_real_ports_egl_fixture PRIVATE
        "${PROJECT_SOURCE_DIR}/include" "${GLINTFX_GENERATED_INCLUDE_DIR}"
        "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tests")
    target_sources(wl_real_ports_egl_fixture PRIVATE ${_glintfx_wl_real_ports_sources}
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp")
    glintfx_add_wayland_xdg_shell_binding(wl_real_ports_egl_fixture)
    glintfx_add_egl(wl_real_ports_egl_fixture)

    glintfx_add_test(connection_failure_test)
    target_include_directories(connection_failure_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(connection_failure_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_context_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_configure_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_requirements.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/frame_callback_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drm_gpu_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_dedup.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_query.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drm_device_facts.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/egl_device_enumeration.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_seam.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_report.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_memory_facts.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/memory_separation_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_version_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_surface_size_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    glintfx_add_wayland_xdg_shell_binding(connection_failure_test)
    glintfx_add_egl(connection_failure_test)

    # NOEXCEPT-ALLOC-B8 fatia F2 (/var/tmp/glintfx-plan/plano-conserto-
    # noexcept.md sec. "F2", GODS_LAWS.md GL-04/GL-09/GL-20/GL-22): read_drm_
    # device_facts() (drm_device_facts.cpp) under a forced allocation
    # failure. Self-contained second compile - unlike gl_proc_address_
    # oom_test.cpp above, this site touches no Wayland/EGL header at all
    # (only <fcntl.h>/<sys/ioctl.h>/<unistd.h>/<drm/*.h>, all Linux-only,
    # which is why this target still lives inside this if(UNIX) block),
    # so drm_device_facts.cpp is the ONLY production .cpp this target
    # needs - the same "second compile needs every callee linked
    # alongside it" reasoning as every other target in this file, with
    # an empty callee list because this .cpp calls out to nothing else.
    glintfx_add_test(drm_device_facts_oom_test)
    target_include_directories(drm_device_facts_oom_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(drm_device_facts_oom_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drm_device_facts.cpp"
    )

    # WL-SEAT fatia S-B (docs/plano-w6a-janela.md fatia 12): the pure-
    # listener half of wayland_seat_adapter - both callbacks
    # (capabilities, name) exercised DIRECTLY with a null wl_seat*
    # proxy, the same "callbacks com proxy nulo" technique window_
    # adapter_listener_test above already uses. Needs only wayland-
    # client itself (wl_seat_interface, the WL_SEAT_CAPABILITY_*
    # bitmask constants, wl_seat_listener) - no xdg-shell protocol
    # binding is reachable from seat_adapter.{hpp,cpp}, so this links
    # GlintfxWaylandClient_* directly (display_connect_failure_test's
    # own block above documents these variables), never glintfx_add_
    # wayland_xdg_shell_binding().
    #
    # display_adapter.cpp/global_catalog.cpp are linked here ONLY
    # because wayland_seat_adapter::open() (compiled into this SAME
    # translation unit, whether or not this test ever calls it)
    # references wayland_display_adapter::globals()/bind() - the same
    # "the whole .cpp is one link unit" reasoning window_adapter_
    # listener_test's own block above already documents for wayland_
    # window_adapter::open(). seat_capabilities.cpp is linked because
    # wl_seat_capabilities() calls seat_capabilities::set_capability().
    #
    # open()/close() themselves (the paths that DO call into a live
    # compositor, including the version-aware wl_seat_release()/wl_
    # seat_destroy() choice in close()) are proven for real by
    # seat_test, inside the container (GODS_LAWS.md GL-09, tests/
    # container/seat_test.cpp), via P-0's own inventory - never by
    # this target.
    glintfx_add_test(seat_adapter_listener_test)
    target_include_directories(seat_adapter_listener_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src"
        ${GlintfxWaylandClient_INCLUDE_DIRS}
    )
    target_sources(seat_adapter_listener_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/seat_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        # INBOX (drenagem 06/09/2026): display_adapter.cpp's own
        # flush_with_retry() now calls bounded_output_wait.cpp's own
        # wait_for_writable_until() - the SAME "second compile needs
        # every callee linked alongside it" reasoning this block's own
        # header comment already gives for connection_failure.cpp
        # right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        # LOOP-RUN fatia 7, conserto pos-revisao (D-W6b-57, 07/09/2026):
        # flush_with_retry() now also calls flush_retry_policy.cpp's
        # own flush_wait_lets_read_decide() - the SAME "second compile
        # needs every callee linked alongside it" reasoning as bounded_
        # output_wait.cpp right above.
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
    )
    target_link_directories(seat_adapter_listener_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(seat_adapter_listener_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(seat_adapter_listener_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-KEYBOARD atom 1 (ordem-wl-entrada.md section 2.1): the seat's
    # version 8 bind and its change route. Same link set as
    # seat_adapter_listener_test above, which it shares a .cpp with.
    glintfx_add_test(wayland_seat_route_test)
    target_include_directories(wayland_seat_route_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src"
        ${GlintfxWaylandClient_INCLUDE_DIRS}
    )
    target_sources(wayland_seat_route_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/seat_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
    )
    target_link_directories(wayland_seat_route_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(wayland_seat_route_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(wayland_seat_route_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-KEYBOARD atom 2: a header-only pair of function pointers.
    glintfx_add_test(wayland_fact_sink_test)
    target_include_directories(wayland_fact_sink_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

    # WL-KEYBOARD atom 3 (ordem-wl-entrada.md section 2.1): modifiers from
    # the wl_keyboard.enter key list, through the evdev table of the core.
    glintfx_add_test(wayland_entered_modifiers_test)
    target_include_directories(wayland_entered_modifiers_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(wayland_entered_modifiers_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/entered_modifiers.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
    )

    # WL-KEYBOARD section 4 (ordem-wl-entrada.md): the injector's pure guard. Needs no
    # compositor and no wayland library; it lives beside the container fixtures.
    glintfx_add_test(container_injection_guard_test)
    target_include_directories(container_injection_guard_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src"
        "${PROJECT_SOURCE_DIR}/tests"
    )

    # WL-POINTER (ordem-wl-entrada.md section 2.2): the pure pieces of the pointer. Each
    # test links only the one source it proves; none needs a compositor.
    glintfx_add_test(wayland_wheel_frame_test)
    target_include_directories(wayland_wheel_frame_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(wayland_wheel_frame_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/wheel_frame.cpp")

    glintfx_add_test(wayland_pointer_frame_test)
    target_include_directories(wayland_pointer_frame_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(wayland_pointer_frame_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_frame.cpp")

    glintfx_add_test(wayland_drawn_arrow_test)
    target_include_directories(wayland_drawn_arrow_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(wayland_drawn_arrow_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drawn_arrow.cpp")

    # INPUT-EVENTS atom 5 (display backend).
    glintfx_add_test(wayland_display_backend_test)
    target_include_directories(wayland_display_backend_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tests"
    )
    glintfx_select_cursor_shape(wayland_display_backend_test)
    target_sources(wayland_display_backend_test PRIVATE
        "${GLINTFX_CURSOR_SHAPE_SOURCE}"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/seat_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_backend.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/seat_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_fact_delivery.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_cursor_fixture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step_roster.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/key_repeat_schedule.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/entered_modifiers.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/err.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/default_cursor.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drawn_arrow.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_requirements.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/wheel_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_configure_sequence.cpp"
    )
    glintfx_add_wayland_xdg_shell_binding(wayland_display_backend_test)
    target_compile_definitions(wayland_display_backend_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_link_directories(wayland_display_backend_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(wayland_display_backend_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(wayland_display_backend_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # INPUT-EVENTS atom 6 (fact delivery).
    glintfx_add_test(wayland_window_fact_delivery_test)
    target_include_directories(wayland_window_fact_delivery_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tests"
    )
    target_sources(wayland_window_fact_delivery_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_fact_delivery.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_cursor_fixture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step_roster.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/key_repeat_schedule.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/entered_modifiers.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/err.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
    )
    target_compile_definitions(wayland_window_fact_delivery_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_link_directories(wayland_window_fact_delivery_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(wayland_window_fact_delivery_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(wayland_window_fact_delivery_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # INPUT-EVENTS atom 7, Wayland half.
    glintfx_add_test(wayland_window_input_attachment_test)
    target_include_directories(wayland_window_input_attachment_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tests"
    )
    glintfx_select_cursor_shape(wayland_window_input_attachment_test)
    target_sources(wayland_window_input_attachment_test PRIVATE
        "${GLINTFX_CURSOR_SHAPE_SOURCE}"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_input_attachment.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_fact_delivery.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_backend.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/seat_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/seat_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_cursor_fixture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step_roster.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/key_repeat_schedule.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/entered_modifiers.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/err.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/default_cursor.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drawn_arrow.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/shell_requirements.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/wheel_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_configure_sequence.cpp"
    )
    glintfx_add_wayland_xdg_shell_binding(wayland_window_input_attachment_test)
    target_compile_definitions(wayland_window_input_attachment_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_link_directories(wayland_window_input_attachment_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(wayland_window_input_attachment_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(wayland_window_input_attachment_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-POINTER atom 11 (ordem-wl-entrada.md section 2.2): the cursor-shape choice, proven
    # against the protocol fake. The same source list as the seat test, plus the fixture.
    glintfx_add_test(wayland_cursor_shape_test)
    target_include_directories(wayland_cursor_shape_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tests")
    glintfx_select_cursor_shape(wayland_cursor_shape_test)
    target_sources(wayland_cursor_shape_test PRIVATE
        "${GLINTFX_CURSOR_SHAPE_SOURCE}"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_cursor_fixture.cpp"
    )
    target_link_directories(wayland_cursor_shape_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(wayland_cursor_shape_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(wayland_cursor_shape_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-POINTER atom 10 (ordem-wl-entrada.md section 2.2): the default cursor against the
    # protocol fake, in its own private socket. Same sources as the cursor-shape test, plus
    # default_cursor and the drawn arrow it paints.
    glintfx_add_test(wayland_default_cursor_test)
    target_include_directories(wayland_default_cursor_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tests")
    glintfx_select_cursor_shape(wayland_default_cursor_test)
    target_sources(wayland_default_cursor_test PRIVATE
        "${GLINTFX_CURSOR_SHAPE_SOURCE}"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/default_cursor.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drawn_arrow.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_cursor_fixture.cpp"
    )
    target_link_directories(wayland_default_cursor_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(wayland_default_cursor_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(wayland_default_cursor_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-POINTER atom 9 (ordem-wl-entrada.md section 2.2): the router that turns the read
    # events into facts. Pure: no protocol types, so it builds without the Wayland headers.
    glintfx_add_test(wayland_pointer_router_test)
    # core/time.cpp is compiled into this target: GLINTFX_API needs the static define here.
    target_compile_definitions(wayland_pointer_router_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_include_directories(wayland_pointer_router_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(wayland_pointer_router_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/wheel_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
    )

    # WL-POINTER atom 9, the protocol half: the adapter against the protocol fake.
    glintfx_add_test(wayland_pointer_adapter_test)
    # core/time.cpp is compiled into this target: GLINTFX_API needs the static define here.
    target_compile_definitions(wayland_pointer_adapter_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_include_directories(wayland_pointer_adapter_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tests")
    glintfx_select_cursor_shape(wayland_pointer_adapter_test)
    target_sources(wayland_pointer_adapter_test PRIVATE
        "${GLINTFX_CURSOR_SHAPE_SOURCE}"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/wheel_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/default_cursor.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drawn_arrow.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_cursor_fixture.cpp"
    )
    target_link_directories(wayland_pointer_adapter_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(wayland_pointer_adapter_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(wayland_pointer_adapter_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-KEYBOARD atom 4: the pure router, then the protocol half against the fake.
    glintfx_add_test(wayland_keyboard_router_test)
    # core/time.cpp is compiled into this target: GLINTFX_API needs the static define here.
    target_compile_definitions(wayland_keyboard_router_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_include_directories(wayland_keyboard_router_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(wayland_keyboard_router_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/entered_modifiers.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
    )

    glintfx_add_test(wayland_keyboard_adapter_test)
    # core/time.cpp is compiled into this target: GLINTFX_API needs the static define here.
    target_compile_definitions(wayland_keyboard_adapter_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_include_directories(wayland_keyboard_adapter_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tests")
    glintfx_select_cursor_shape(wayland_keyboard_adapter_test)
    target_sources(wayland_keyboard_adapter_test PRIVATE
        "${GLINTFX_CURSOR_SHAPE_SOURCE}"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/entered_modifiers.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/default_cursor.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drawn_arrow.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_cursor_fixture.cpp"
    )
    target_link_directories(wayland_keyboard_adapter_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(wayland_keyboard_adapter_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(wayland_keyboard_adapter_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-KEYBOARD atom 5: the seat layer, against the protocol fake. Same source set as the
    # keyboard adapter test, plus the seat layer itself and the capabilities type.
    glintfx_add_test(wayland_seat_input_test)
    # core/time.cpp is compiled into this target: GLINTFX_API needs the static define here.
    target_compile_definitions(wayland_seat_input_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_include_directories(wayland_seat_input_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tests")
    glintfx_select_cursor_shape(wayland_seat_input_test)
    target_sources(wayland_seat_input_test PRIVATE
        "${GLINTFX_CURSOR_SHAPE_SOURCE}"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/seat_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/keyboard_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_event_router.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/wheel_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/pointer_frame.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/entered_modifiers.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/default_cursor.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/drawn_arrow.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/global_catalog.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/connection_failure.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_fake/fake_compositor.cpp"
        "${PROJECT_SOURCE_DIR}/tests/wayland_cursor_fixture.cpp"
    )
    target_link_directories(wayland_seat_input_test PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(wayland_seat_input_test PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(wayland_seat_input_test PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})

    # WL-KEYBOARD atom 6: the window's input step and repeat, with no protocol. Built from the
    # input core sources the step uses, which the library also compiles.
    glintfx_add_test(wayland_window_input_test)
    # core/time.cpp is compiled into this target: GLINTFX_API needs the static define here.
    target_compile_definitions(wayland_window_input_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_include_directories(wayland_window_input_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(wayland_window_input_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/key_repeat_schedule.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
    )
endif()

# WIN-DISPLAY fatia 3 (TODO.md, GODS_LAWS.md GL-04/GL-09): the Windows
# counterpart of display_connect_failure_test above - the real success
# path this time, proved live on the windows-latest GitHub Actions
# runner (the same runner tests/win32_runner_probe_test.cpp already
# proves hands out a real, interactive window station). Guarded the
# same "declared absence, not silence" shape win32_runner_probe_test's
# own if(WIN32) block already uses.
if(WIN32)
    # win32_display_adapter has no GLINTFX_API (deliberately - GODS_
    # LAWS.md GL-19/WIN-DISPLAY, "nada e exportado"), so glintfx.dll's
    # own hidden visibility never puts its methods in the exported
    # symbol table. This test compiles display_adapter.cpp a SECOND
    # time, directly into its own object set - the exact same technique
    # display_connect_failure_test above uses for wayland_display_
    # adapter - rather than trying (and failing) to link the DLL's own
    # hidden copy.
    glintfx_add_test(win32_display_connect_test)
    target_include_directories(win32_display_connect_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_display_connect_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        # window_message_route.cpp/window_state.cpp - link-only (X-2/
        # WIN-WINDOW fatia 9's own review, GODS_LAWS.md GL-04): display_
        # adapter.cpp's own shared window_proc has a real call to win32_
        # window_adapter_route_message() (window_message_route.hpp),
        # which must resolve at LINK time even though this fixture's own
        # message-only window never reaches the branch that calls it
        # (win32_window_adapter's own instances are never created here -
        # see window_message_route.hpp's own "SAFE ONLY BECAUSE OF WHAT
        # THE FOUR MESSAGE TYPES THEMSELVES MEAN" paragraph). window_
        # state.cpp is handle_message()'s own dependency, not window_
        # adapter.cpp's open()/set_title() ones - see window_message_
        # route.cpp's own header comment for why THIS pair, not the
        # whole of window_adapter.cpp plus app_user_model_id.cpp.
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
    )
    target_link_libraries(win32_display_connect_test PRIVATE user32)
endif()

# PARITY-GATE (achado do servidor real, 05/09/2026, run 34043723220):
# o par Windows de tests/display_native_display_test.cpp - o mesmo
# fato de fronteira (o acessor de handle nativo comeca nulo antes de
# open()), so que para win32_display_adapter::native_handle() em vez
# de wayland_display_adapter::native_display(). Mesmo if(WIN32)/
# segunda-compilacao que win32_display_connect_test acima (win32_
# display_adapter nao tem GLINTFX_API - GODS_LAWS.md GL-19).
if(WIN32)
    glintfx_add_test(win32_display_native_handle_test)
    target_include_directories(win32_display_native_handle_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_display_native_handle_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        # window_message_route.cpp/window_state.cpp - link-only, mesma
        # razao do bloco win32_display_connect_test acima (o wndproc
        # compartilhado de display_adapter.cpp chama win32_window_
        # adapter_route_message() em tempo de link, mesmo o adaptador
        # sob teste nunca chegando a abrir uma janela real aqui).
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
    )
    target_link_libraries(win32_display_native_handle_test PRIVATE user32)
endif()

# WIN-WINDOW fatia 7 (X-1', docs/plano-w6a-janela.md, D-W6a-16,
# 05/09/2026): the two witnesses of THIS fatia's own fix for F2 (the
# fixed window-class name measured against `main` at 270bef3, before
# this fatia - a second win32_display_adapter::open() in the same
# process used to refuse with ERROR_CLASS_ALREADY_EXISTS). Same
# if(WIN32)/second-compilation shape as win32_display_connect_test
# right above (win32_display_adapter has no GLINTFX_API, glintfx.dll's
# own hidden visibility never exports these methods).
if(WIN32)
    # Provokes the SAME refusal on purpose, against a single adapter,
    # by pre-registering (from outside the adapter) the exact name
    # class_name_for() says open() is about to ask for - see this
    # file's own header comment for why a per-instance name (D-W6a-16)
    # means the test has to COMPUTE that name rather than reuse a
    # single well-known constant.
    glintfx_add_test(win32_display_refusal_test)
    target_include_directories(win32_display_refusal_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_display_refusal_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        # window_message_route.cpp/window_state.cpp - link-only, same
        # reason as win32_display_connect_test's own block above (see
        # its comment for the full reasoning).
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
    )
    target_link_libraries(win32_display_refusal_test PRIVATE user32)

    # NAMED "two_displays_test", not "win32_two_displays_test" -
    # docs/plano-w6a-janela.md fatia 7's own "Par no portao" column
    # requires this EXACT name so P-0's inventory (tests/tools/
    # check_test_parity.py) can line it up against the Wayland side's
    # own container fixture of the same name, staged separately under
    # tests/container/ - never a per-platform prefix here. Opens TWO
    # win32_display_adapter instances in the same process; before this
    # fatia's fix, the second open() would have failed exactly the way
    # win32_display_refusal_test provokes on purpose above.
    glintfx_add_test(two_displays_test)
    target_include_directories(two_displays_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(two_displays_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        # window_message_route.cpp/window_state.cpp - link-only, same
        # reason as win32_display_connect_test's own block above (see
        # its comment for the full reasoning).
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
    )
    target_link_libraries(two_displays_test PRIVATE user32)

    # WIN-INPUT atom 13, section 5: the window class of this program carries the system arrow.
    glintfx_add_test(window_class_arrow_test)
    target_include_directories(window_class_arrow_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(window_class_arrow_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
    )
    target_link_libraries(window_class_arrow_test PRIVATE user32)
endif()

# Y-1 (docs/plano-w6a-janela.md fatia 13, TODO.md WIN-SEAT): the Win32
# counterpart of fatia 12's own S-B (Wayland seat, src/platform/
# wayland/). Same if(WIN32)/second-compilation shape as win32_display_
# connect_test/win32_display_refusal_test above (win32_seat_adapter has
# no GLINTFX_API, glintfx.dll's own hidden visibility never exports
# these methods).
if(WIN32)
    # "listas sinteticas" (the plan's own name for this fixture):
    # win32_seat_adapter::translate() exercised directly against
    # hand-built RAWINPUTDEVICELIST arrays and digitizer bitmasks - no
    # window, no RegisterRawInputDevices. display_adapter.cpp is linked
    # alongside it only because seat_adapter.hpp includes display_
    # adapter.hpp (win32_seat_adapter::open() takes a `const win32_
    # display_adapter &`) - this fixture never calls open(). Alias of
    # seat_adapter_listener_test (tests/parity_aliases.txt) - same
    # "proxy nulo"/"listas sinteticas" role, different mechanism
    # (GODS_LAWS.md GL-04).
    glintfx_add_test(win32_seat_translation_test)
    target_include_directories(win32_seat_translation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_seat_translation_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/seat_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/device_change_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
        # window_message_route.cpp/window_state.cpp - link-only, same
        # reason as win32_display_connect_test's own block above (see
        # its comment for the full reasoning) - display_adapter.cpp is
        # what actually references win32_window_adapter_route_message()
        # here, not seat_adapter.cpp.
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
    )
    target_link_libraries(win32_seat_translation_test PRIVATE user32)

    # NAMED "seat_test", not "win32_seat_test" - same requirement as
    # two_displays_test above (docs/plano-w6a-janela.md fatia 13's own
    # "Par no portao" column, tests/container/seat_test.cpp's own
    # header comment): P-0's inventory needs this EXACT name to line up
    # against the Wayland side's own container fixture of the same
    # name. A real win32_display_adapter and a real win32_seat_adapter
    # opened against the windows-latest runner - RegisterRawInput
    # Devices for real, capabilities() read from the runner's own
    # GetRawInputDeviceList()/GetSystemMetrics(SM_DIGITIZER), and a
    # SYNTHETIC WM_INPUT_DEVICE_CHANGE (SendMessageW, never a real
    # unplug/replug) proving the GWLP_WNDPROC subclass routes to this
    # adapter instance - see this fixture's own header comment.
    glintfx_add_test(seat_test)
    target_include_directories(seat_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(seat_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/seat_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/device_change_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
        # window_message_route.cpp/window_state.cpp - link-only, same
        # reason as win32_display_connect_test's own block above (see
        # its comment for the full reasoning) - display_adapter.cpp is
        # what actually references win32_window_adapter_route_message()
        # here, not seat_adapter.cpp.
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
    )
    target_link_libraries(seat_test PRIVATE user32)

    # SF-1 of WIN-SEAT's 09/09/2026 reopening (win-seat.md sec. 3, D-WS-7,
    # D-090918): two_seats_test, the case §1.1 of that plan named as
    # never having had a test - two win32_seat_adapter instances in the
    # SAME process, proving each holds its OWN pair of RegisterDevice
    # NotificationW handles (device_notification_count() == 2 in each,
    # independent of the other), and that closing ONE never disturbs the
    # OTHER (a real, if synthetic, exercise of the exact defect a
    # process-wide RIDEV_REMOVE would have had). NAMED "two_seats_test",
    # not "win32_two_seats_test" - same "no platform prefix" requirement
    # tests/two_displays_test.cpp's own header comment documents for its
    # own name, so tests/tools/check_test_parity.py's own P-0 inventory
    # lines this up against the Wayland side's own container fixture of
    # the same name (tests/container/two_seats_test.cpp).
    glintfx_add_test(two_seats_test)
    target_include_directories(two_seats_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(two_seats_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/seat_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/device_change_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
    )
    target_link_libraries(two_seats_test PRIVATE user32)
endif()

# X-2 (docs/plano-w6a-janela.md fatia 9, TODO.md WIN-WINDOW): win32_
# window_adapter, the Windows counterpart of WL-WINDOW's own W-E
# (window_adapter_listener_test above). Same if(WIN32)/second-
# compilation shape as win32_display_connect_test/win32_seat_
# translation_test above (win32_window_adapter has no GLINTFX_API,
# glintfx.dll's own hidden visibility never exports these methods) -
# display_adapter.cpp is linked alongside both fixtures below because
# window_adapter.cpp's own window_proc extension (window_message_
# route.hpp) lives there, and window_adapter.hpp takes a `const win32_
# display_adapter &`; window_state.cpp/window_desc_validation.cpp/
# core/text/utf8.cpp because win32_window_adapter::open() calls
# validate_window_text_field() (D-W6a-23) and writes into window_state
# (D-W5-14). app_user_model_id.cpp (D-W6a-21) is linked so the
# application_id path compiles, even though neither fixture below
# exercises it against a real property store.
if(WIN32)
    # "mensagens sinteticas" (the plan's own name for this fixture):
    # handle_message() exercised DIRECTLY with hand-built wParam/lParam
    # values - no window, no CreateWindowExW, no live message queue.
    # Alias of window_adapter_listener_test (tests/parity_aliases.txt) -
    # same "proxy nulo"/"listas sinteticas"/"mensagens sinteticas" role,
    # different mechanism (GODS_LAWS.md GL-04).
    glintfx_add_test(win32_message_translation_test)
    target_include_directories(win32_message_translation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_message_translation_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        # window_message_route.cpp: handle_message() itself now lives
        # here, split out of window_adapter.cpp (X-2/WIN-WINDOW fatia 9's
        # own review, GODS_LAWS.md GL-17/GL-04) - this fixture calls it
        # directly ("mensagens sinteticas" above), so it is no longer
        # optional the way it is for the display/seat-only fixtures.
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    target_link_libraries(win32_message_translation_test PRIVATE user32 shell32 ole32 propsys)

    # WIN-INPUT commit 1 (ordem-win-input.md §1.1): the pure half runs anywhere
    # (no window), the window half needs a display and runs serially.
    glintfx_add_test(win32_input_route_test)
    target_include_directories(win32_input_route_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_input_route_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    target_link_libraries(win32_input_route_test PRIVATE user32 shell32 ole32 propsys)

    glintfx_add_test(win32_input_route_window_test)
    target_include_directories(win32_input_route_window_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_input_route_window_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    target_link_libraries(win32_input_route_window_test PRIVATE user32 shell32 ole32 propsys)
    set_tests_properties(win32_input_route_window_test PROPERTIES RUN_SERIAL TRUE)

    # Route gate for the four window messages: a window reaches the route only
    # through the birth record its creation carried (window_message.hpp). Real
    # windows and two message-only windows, so it runs serially.
    glintfx_add_test(win32_window_mark_test)
    target_include_directories(win32_window_mark_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_window_mark_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/seat_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/device_change_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    target_link_libraries(win32_window_mark_test PRIVATE user32 shell32 ole32 propsys)
    set_tests_properties(win32_window_mark_test PROPERTIES RUN_SERIAL TRUE)

    # WIN-INPUT commit 2 (ordem-win-input.md §1.1 atoms 2-3, §1.2 atom 4): pure
    # tests with injected fakes; they need no window, so no RUN_SERIAL.
    foreach(input_atom_test IN ITEMS key_state_reader_test modifier_virtual_key_test key_message_test)
        glintfx_add_test(${input_atom_test})
        target_include_directories(${input_atom_test} PRIVATE "${PROJECT_SOURCE_DIR}/src")
        target_sources(${input_atom_test} PRIVATE
            "${PROJECT_SOURCE_DIR}/src/platform/win32/key_state_reader.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/modifier_virtual_key.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/key_message.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        )
        target_link_libraries(${input_atom_test} PRIVATE user32)
    endforeach()

    # WIN-INPUT atoms 5-8 (ordem-win-input.md §1.2): the pure tests run anywhere with no
    # window; the window-level M case needs a display and runs serially.
    # Written out one by one, not in the foreach: the citation gate's name inventory reads
    # glintfx_add_test(<name>) literally (D-WP1-0196; PORTAO-CITACOES-CEGO-FOREACH). The loop only wires targets.
    glintfx_add_test(keys_down_before_focus_test)
    glintfx_add_test(missed_key_release_test)
    glintfx_add_test(window_keyboard_test)
    glintfx_add_test(window_input_test)
    foreach(input_atom_test IN ITEMS keys_down_before_focus_test missed_key_release_test window_keyboard_test window_input_test)
        target_include_directories(${input_atom_test} PRIVATE "${PROJECT_SOURCE_DIR}/src")
        target_sources(${input_atom_test} PRIVATE
            "${PROJECT_SOURCE_DIR}/src/platform/win32/key_state_reader.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/modifier_virtual_key.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/key_message.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/keys_down_before_focus.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/missed_key_release.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/window_keyboard.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/window_mouse.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
            "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        )
        target_link_libraries(${input_atom_test} PRIVATE user32)
    endforeach()

    glintfx_add_test(window_input_window_test)
    target_include_directories(window_input_window_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(window_input_window_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_state_reader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/modifier_virtual_key.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/keys_down_before_focus.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/missed_key_release.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_keyboard.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_mouse.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    target_link_libraries(window_input_window_test PRIVATE user32 shell32 ole32 propsys)
    set_tests_properties(window_input_window_test PROPERTIES RUN_SERIAL TRUE)

    # INPUT-EVENTS atom 7 (Windows half): the keyboard sources, the system's button count and the
    # link of a real window to its input. Same source set as window_input_window_test, plus the
    # two new files of this atom. Runs only on the Windows CI (a real window, RUN_SERIAL).
    glintfx_add_test(win32_window_input_attachment_test)
    target_include_directories(win32_window_input_attachment_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_window_input_attachment_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_state_reader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/modifier_virtual_key.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/keys_down_before_focus.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/missed_key_release.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_keyboard.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_mouse.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/system_keyboard_sources.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input_attachment.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    target_link_libraries(win32_window_input_attachment_test PRIVATE user32 shell32 ole32 propsys)
    set_tests_properties(win32_window_input_attachment_test PROPERTIES RUN_SERIAL TRUE)

    # WIN-INPUT commit 6: the SendInput keyboard test. Rule 5 of the order (RUN_SERIAL): focus,
    # keyboard and mouse are one thing on the runner. Only the Windows CI runs it.
    glintfx_add_test(win32_keyboard_sendinput_test)
    target_include_directories(win32_keyboard_sendinput_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_keyboard_sendinput_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_state_reader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/modifier_virtual_key.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/keys_down_before_focus.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/missed_key_release.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_keyboard.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_mouse.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    target_link_libraries(win32_keyboard_sendinput_test PRIVATE user32 shell32 ole32 propsys)
    set_tests_properties(win32_keyboard_sendinput_test PROPERTIES RUN_SERIAL TRUE)

    glintfx_add_test(win32_mouse_sendinput_test)
    target_include_directories(win32_mouse_sendinput_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_mouse_sendinput_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_state_reader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/modifier_virtual_key.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/keys_down_before_focus.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/missed_key_release.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_keyboard.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_mouse.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    target_link_libraries(win32_mouse_sendinput_test PRIVATE user32 shell32 ole32 propsys)
    set_tests_properties(win32_mouse_sendinput_test PROPERTIES RUN_SERIAL TRUE)

    # WIN-INPUT atoms 9 and 12 (PR 3, commit 7): the pointer message reader and the mouse button count.
    glintfx_add_test(pointer_message_test)
    target_include_directories(pointer_message_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(pointer_message_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
    )
    target_link_libraries(pointer_message_test PRIVATE user32)

    # WIN-INPUT atoms 10 and 11 (PR 3, commit 8): the capture rule and the pointer presence rule.
    glintfx_add_test(pointer_capture_test)
    target_include_directories(pointer_capture_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(pointer_capture_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
    )

    glintfx_add_test(mouse_presence_test)
    target_include_directories(mouse_presence_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(mouse_presence_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
    )

    # WIN-INPUT atom 13 (PR 3, commit 9): the window mouse, with the step and the pure seams.
    glintfx_add_test(window_mouse_test)
    target_include_directories(window_mouse_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(window_mouse_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_mouse.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_mouse.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_keyboard.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_state_reader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/modifier_virtual_key.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/keys_down_before_focus.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/missed_key_release.cpp"
    )

    # Sec. 5 risk 6 of the plan ("WM_CLOSE devolvido a DefWindowProc"):
    # a REAL window (windows-latest runner, the same interactive window
    # station win32_display_connect_test.cpp already proves), a REAL
    # SendMessageW(WM_CLOSE) from the creating thread, and IsWindow()
    # still true afterward - the half win32_message_translation_test
    # above cannot prove without a live HWND. Alias of window_adapter_
    # listener_test (tests/parity_aliases.txt): the "close pegajoso e
    # janela viva" case is the same fact the Wayland side's own
    # xdg_toplevel_close case already covers, by a completely different
    # mechanism (GODS_LAWS.md GL-04).
    glintfx_add_test(win32_window_close_request_test)
    target_include_directories(win32_window_close_request_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_window_close_request_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        # window_message_route.cpp: the real SendMessageW(WM_CLOSE) below
        # reaches handle_message() through display_adapter.cpp's own
        # shared window_proc, exactly like production code - split out
        # of window_adapter.cpp (X-2/WIN-WINDOW fatia 9's own review,
        # GODS_LAWS.md GL-17/GL-04), so it is linked here explicitly now.
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
    )
    target_link_libraries(win32_window_close_request_test PRIVATE user32 shell32 ole32 propsys)
endif()

# X-WGL (docs/plano-w6b-placa-e-laco.md fatia 4, D-W6b-1/4/6/7/17/18,
# GODS_LAWS.md GL-04/GL-09/GL-40): the Win32 mirror of W-EGL's own frame_
# callback_sequence_test/egl_probe_smoke (fatia 3) - win32_gl_context_
# adapter, wgl_extension_loader and wgl_proc_address have no GLINTFX_
# API (GODS_LAWS.md GL-19), so every fixture below compiles the
# production .cpp files a SECOND time, the same technique every other
# win32/*_test target above already uses.
if(WIN32)
    # No window, no device context, no rendering context at all (this
    # fixture's own header comment) - only wgl_proc_address.cpp itself,
    # linked against opengl32 the same way glintfx_library now does
    # (src/platform/win32/CMakeLists.txt).
    glintfx_add_test(win32_wgl_proc_address_test)
    target_include_directories(win32_wgl_proc_address_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_wgl_proc_address_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_proc_address.cpp"
    )
    target_link_libraries(win32_wgl_proc_address_test PRIVATE opengl32)

    # win32_gl_proc_address_oom_test - PARITY-GATE found gl_proc_address_
    # oom_test (if(UNIX) above) with no counterpart here (NOEXCEPT-
    # ALLOC-B8 fatia F1). Same minimal shape as the target right above
    # (only wgl_proc_address.cpp against opengl32) - the test file's own
    # header comment declares why this is PLAN B (calling resolve_wgl_
    # proc_address() directly) instead of compiling wgl_context_adapter.
    # cpp a second time.
    glintfx_add_test(win32_gl_proc_address_oom_test)
    target_include_directories(win32_gl_proc_address_oom_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_gl_proc_address_oom_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_proc_address.cpp"
    )
    target_link_libraries(win32_gl_proc_address_oom_test PRIVATE opengl32)

    # The disposable-window dance (wgl_extension_loader.hpp's own
    # header comment) needs RegisterClassExW/CreateWindowExW (user32),
    # ChoosePixelFormat/SetPixelFormat/DescribePixelFormat (gdi32) and
    # wglCreateContext/wglMakeCurrent/wglDeleteContext/wglGetProcAddress
    # (opengl32) - the same three libraries tests/win32_runner_probe_
    # test.cpp's own CMakeLists.txt block already links for the
    # identical set of calls.
    glintfx_add_test(win32_wgl_extension_loader_test)
    target_include_directories(win32_wgl_extension_loader_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_wgl_extension_loader_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_extension_loader.cpp"
    )
    target_link_libraries(win32_wgl_extension_loader_test PRIVATE user32 gdi32 opengl32)

    # dxcore_reader_probe_test - GL-GPU-KIND (docs/plano-w6b-fatias-5b-
    # revisao.md sec. 4.6): "the leitor ran against the real system and
    # this is what it saw", paired with tests/container/egl_device_
    # reader_probe.cpp (tests/parity_aliases.txt) - the SAME "link src/
    # directly, no guard needed inside an already-if(WIN32) block"
    # shape win32_wgl_extension_loader_test just above uses. No system
    # library beyond what dxcore_adapter_enumeration.cpp itself needs
    # (kernel32's LoadLibraryW/GetProcAddress, already linked
    # transitively through user32/the CRT - dxcore.dll is NEVER a link-
    # time dependency, only a runtime LoadLibraryW target).
    glintfx_add_test(dxcore_reader_probe_test)
    target_include_directories(dxcore_reader_probe_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(dxcore_reader_probe_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_adapter_enumeration.cpp"
    )

    # dxcore_system_load_test - DXCORE-LOAD-SYSTEM32: dxcore.dll must come from the system directory.
    # The test and the local library it is compared with have a folder of their own, never this one,
    # where Mesa's opengl32 and every other test live. Registered by hand: glintfx_add_test() links the
    # library and refuses a target with its own output folder.
    set(_glintfx_system_load_dir "$<1:${CMAKE_CURRENT_BINARY_DIR}/system_load>")
    add_library(dxcore_local_standin SHARED "${CMAKE_CURRENT_SOURCE_DIR}/dxcore_local_standin.cpp")
    glintfx_apply_compile_options(dxcore_local_standin)
    set_target_properties(dxcore_local_standin PROPERTIES
        PREFIX ""
        OUTPUT_NAME dxcore
        RUNTIME_OUTPUT_DIRECTORY "${_glintfx_system_load_dir}"
        ARCHIVE_OUTPUT_DIRECTORY "${_glintfx_system_load_dir}"
    )
    # It does not link glintfx::glintfx, in either mode: the shared library brings its own system
    # dependencies into the process before the case starts, and the case needs a process in which
    # dxcore.dll is loaded only by the call under test. The unit under test is the same source
    # file, compiled into the test.
    add_executable(dxcore_system_load_test
        "${CMAKE_CURRENT_SOURCE_DIR}/dxcore_system_load_test.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_adapter_enumeration.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/err.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
    )
    target_include_directories(dxcore_system_load_test PRIVATE
        "${PROJECT_SOURCE_DIR}/include"
        "${GLINTFX_GENERATED_INCLUDE_DIR}"
        "${PROJECT_SOURCE_DIR}/src"
    )
    target_compile_definitions(dxcore_system_load_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_link_libraries(dxcore_system_load_test PRIVATE glintfx_test_harness)
    glintfx_apply_compile_options(dxcore_system_load_test)
    set_target_properties(dxcore_system_load_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${_glintfx_system_load_dir}"
    )
    add_dependencies(dxcore_system_load_test dxcore_local_standin)
    add_test(NAME dxcore_system_load_test COMMAND dxcore_system_load_test)
    set_tests_properties(dxcore_system_load_test PROPERTIES LABELS unit)

    # win32_iconic_present_test - NAMED to line up with docs/plano-w6b-
    # placa-e-laco.md's own fatia 4 table row ("Prova Windows" column):
    # a REAL win32_display_adapter + win32_window_adapter + win32_gl_
    # context_adapter, the same "second compilation" set win32_window_
    # close_request_test above already links, plus this fatia's own
    # three GL atoms and gl_version_policy.cpp (create_context()'s own
    # dependency, fatia 2b, already frozen).
    glintfx_add_test(win32_iconic_present_test)
    target_include_directories(win32_iconic_present_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_iconic_present_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_context_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/first_present_map.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_pixel_format_cascade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_extension_loader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_proc_address.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_version_policy.cpp"
        # GL-GPU-KIND (achado do team-lead, 07/09/2026 - o mesmo defeito do
        # Containerfile, num segundo lugar onde fontes sao listadas a mao):
        # wgl_context_adapter.cpp's own #include list (this file's own
        # header comment) pulls in every one of these six - LNK2019 for
        # all of them until this line existed.
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_memory_facts.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_seam.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/memory_separation_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_adapter_enumeration.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_adapter_match.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_gpu_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/gl_device_luid.cpp"
        # CORE-LOG CL-7 (CORE-LOG-CI, run 34329543846, commit 1b072c6) -
        # TERCEIRA encarnacao do mesmo defeito nomeado no comentario acima
        # (07/09/2026: seis arquivos GL-GPU-KIND faltando; 09/09/2026:
        # gpu_kind_report.cpp faltando, o atomo novo que CL-7 fez wgl_
        # context_adapter.cpp's own classify_current_gpu() chamar).
        # LNK2019 nos dois simbolos, LNK1120 no executavel:
        #   wgl_context_adapter.cpp.obj : error LNK2019: unresolved
        #     external symbol "...resolve_gpu_kind_report(...)"
        #   wgl_context_adapter.cpp.obj : error LNK2019: unresolved
        #     external symbol "...report_gpu_kind_resolved(...)"
        #   tests\win32_iconic_present_test.exe : fatal error LNK1120:
        #     2 unresolved externals
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_report.cpp"
    )
    target_link_libraries(win32_iconic_present_test PRIVATE user32 shell32 ole32 propsys gdi32 opengl32)

    # win32_first_present_maps_test - WIN-MAP-FIRST-PRESENT (D-W8-38, D-W8-41): the first presented
    # frame maps the window, once, even when the process was launched with SW_HIDE. Same object set
    # as win32_iconic_present_test (a REAL display + window + WGL context); plus the atom that maps.
    # RUN_SERIAL: it shows a real top-level window, and another test window opened in parallel would
    # cover it (the same reasoning as the C2b capture test, D-W8-40).
    glintfx_add_test(win32_first_present_maps_test)
    target_include_directories(win32_first_present_maps_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_first_present_maps_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_context_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/first_present_map.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_pixel_format_cascade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_extension_loader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_proc_address.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_version_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_memory_facts.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_seam.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/memory_separation_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_adapter_enumeration.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_adapter_match.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_gpu_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/gl_device_luid.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_report.cpp"
    )
    target_link_libraries(win32_first_present_maps_test PRIVATE user32 shell32 ole32 propsys gdi32 opengl32)
    set_tests_properties(win32_first_present_maps_test PROPERTIES RUN_SERIAL TRUE)

    # win32_wait_events_test - LOOP-RUN fatia 7 (docs/plano-w6b-fatias-
    # 6-8.md sec. 8.2, D-W6b-50, "Prova Windows" column): the Win32
    # mirror of tests/container/wait_events_smoke.cpp, over a REAL
    # win32_display_adapter, same "second compilation" set win32_
    # display_connect_test above already links (win32_display_adapter's
    # own message-only window shares the SAME window_proc/GWLP_USERDATA
    # routing every other win32 fixture in this suite reuses).
    glintfx_add_test(win32_wait_events_test)
    target_include_directories(win32_wait_events_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_wait_events_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        # window_message_route.cpp/window_state.cpp - link-only, the
        # SAME reasoning win32_display_connect_test's own comment above
        # gives in full for the identical pair.
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        # LOOP-RUN, INSTRUMENTAR O TETO (15/09/2026, plano espera-win32.md
        # sec. 5.2 item 3): wait_for_frame_cap() (platform/loop/
        # loop_engine.hpp) e' um template, header-only - mas frame_cap_
        # schedule::plan() (platform/loop/frame_cap_schedule.cpp) que ele
        # chama NAO e', e sem esta linha o novo caso win32_wait_events_
        # frame_cap_30hz_motor_isolated_from_fiacao falha o link
        # (LNK2019 em frame_cap_schedule::plan()).
        "${PROJECT_SOURCE_DIR}/src/platform/loop/frame_cap_schedule.cpp"
    )
    target_link_libraries(win32_wait_events_test PRIVATE user32)
    # RUN_SERIAL (F1): wall-clock bands (40..500 ms, 30 ticks in 900..1500 ms); a parallel neighbour on a
    # 4 vCPU runner, ASan or Debug, would be measured as part of the cap.
    set_tests_properties(win32_wait_events_test PROPERTIES RUN_SERIAL TRUE)
endif()

# INPUT-EVENTS (c7, ordem-input-events.md sec. 6.1 and 8, commit 7): input_parity_test is ONE binary, the shared
# input parity. Its sources (keyboard, windows, events, mouse, walk) and the SendInput driver are linked together;
# GLINTFX_TEST supplies main() through glintfx_test_harness. Windows side only: the Linux side is the container
# fixture in tests/container/Containerfile, never a second ctest registration here.
if(WIN32)
    add_executable(input_parity_test
        "${CMAKE_CURRENT_SOURCE_DIR}/parity/input_keyboard_test.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/parity/input_windows_test.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/parity/input_events_test.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/parity/input_mouse_test.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/parity/input_walk_test.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/parity/input_driver_win32.cpp")
    target_include_directories(input_parity_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/examples")
    target_link_libraries(input_parity_test PRIVATE glintfx::glintfx glintfx_test_harness user32)
    glintfx_apply_compile_options(input_parity_test)
    glintfx_copy_runtime_dlls_after_build(input_parity_test)
    add_test(NAME input_parity_test COMMAND input_parity_test)
    set_tests_properties(input_parity_test PROPERTIES LABELS consume RUN_SERIAL TRUE)
endif()

# CTEST-REG (cabecalho de tests/window_input_facade_test.cpp, que promete o Windows e o contêiner Linux): o teste abre
# uma janela real pela API publica, entao roda no ctest do Windows com a biblioteca instalada/alvo, como input_parity_test,
# e RUN_SERIAL. No Linux ele e o caso do contêiner Wayland (tests/container/Containerfile), nunca um registro aqui.
if(WIN32)
    add_executable(window_input_facade_test "${CMAKE_CURRENT_SOURCE_DIR}/window_input_facade_test.cpp")
    target_include_directories(window_input_facade_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(window_input_facade_test PRIVATE glintfx::glintfx glintfx_test_harness)
    glintfx_apply_compile_options(window_input_facade_test)
    glintfx_copy_runtime_dlls_after_build(window_input_facade_test)
    add_test(NAME window_input_facade_test COMMAND window_input_facade_test)
    set_tests_properties(window_input_facade_test PROPERTIES LABELS consume RUN_SERIAL TRUE)
endif()

# WL-WINDOW-HANDLE (docs/plano-w6a-janela.md fatia 11, absorved into
# one fatia by the CTO's own decision): window_parity_test.cpp
# (tests/parity/) is the ONE file, only-public-API, no-#if proof this
# project's own paridade law (GODS_LAWS.md GL-04) exists to require -
# see that file's own header comment. NOT registered through
# glintfx_add_test() (cmake/GlintfxTest.cmake): that function expects a
# GLINTFX_TEST-based source using glintfx_test_harness, and this file
# is a plain int main() on purpose, the SAME shape the Linux side needs
# to be staged and run as a container fixture (tests/container/
# Containerfile) unchanged. Linked against the PUBLIC glintfx::glintfx
# target directly (never a second recompilation of internal sources -
# the whole point of this fixture is proving the PACKAGED facade
# works), if(WIN32) only: the Linux side of this SAME name is the
# container fixture P-0 (tests/tools/check_container_fixture_
# inventory.py) feeds into the paridade inventory instead, never a
# second ctest registration here.
if(WIN32)
    add_executable(window_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/window_parity_test.cpp")
    target_link_libraries(window_parity_test PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(window_parity_test)
    glintfx_copy_runtime_dlls_after_build(window_parity_test)
    add_test(NAME window_parity_test COMMAND window_parity_test)
    set_tests_properties(window_parity_test PROPERTIES LABELS consume)
endif()

# GL-CONTEXT fatia 5, P-GL (docs/plano-w6b-fatias-5.md sec. 3, D-W6b-
# 29): gl_context_parity_test.cpp (tests/parity/) is window_parity_
# test's own gemeo one layer up - ONE file, only-public-API, no-#if,
# proving gltfx_gl_context behaves identically on both systems
# (GODS_LAWS.md GL-04). Same mechanism as window_parity_test right
# above: linked against the PUBLIC glintfx::glintfx target directly,
# if(WIN32) only here - the Linux side of this SAME name is the
# container fixture P-0 feeds into the paridade inventory instead.
# RUN_SERIAL (PRESENT-EMPTY-FRAME, D-W8-58): now that a refused swap reproves at once, the vsync=off cell times
# 60 REAL presentations against the budget of its presentation class (D-W8-70); ctest running another test in parallel on the same runner
# already falsified a timing measurement on Windows (LOOP-HIDDEN-SERIAL below).
# _CRT_SECURE_NO_WARNINGS only on THIS target (D-W8-70): the test reads GLINTFX_PRESENT_PACING and WGL_SWAP_INTERVAL
# with std::getenv, which MSVC flags as C4996 (an error under /WX), and the parity source may not carry an #if to hide
# it (the same reasoning as present_empty_frame_parity_test below).
if(WIN32)
    add_executable(gl_context_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/gl_context_parity_test.cpp")
    target_link_libraries(gl_context_parity_test PRIVATE glintfx::glintfx)
    target_compile_definitions(gl_context_parity_test PRIVATE _CRT_SECURE_NO_WARNINGS)
    glintfx_apply_compile_options(gl_context_parity_test)
    glintfx_copy_runtime_dlls_after_build(gl_context_parity_test)
    add_test(NAME gl_context_parity_test COMMAND gl_context_parity_test)
    set_tests_properties(gl_context_parity_test PROPERTIES LABELS consume RUN_SERIAL TRUE)
endif()

# LOOP-RUN fatia 8, sub-fatia S4 (loop-fix.md sec. S4.6): loop_parity_
# test.cpp (tests/parity/) is the third member of the window_parity_
# test/gl_context_parity_test family - ONE file, only-public-API,
# no-#if, proving gltfx_loop behaves identically on both systems
# (GODS_LAWS.md GL-04), this time over the WHOLE stack (display, window,
# graphics context and loop) through the packaged library boundary.
# Same mechanism as the two above: linked against the PUBLIC glintfx::
# glintfx target directly, if(WIN32) only here - the Linux side of this
# SAME name is the container fixture P-0 (tests/tools/check_container_
# fixture_inventory.py) feeds into the paridade inventory instead,
# never a second ctest registration here.
if(WIN32)
    add_executable(loop_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/loop_parity_test.cpp")
    target_include_directories(loop_parity_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(loop_parity_test PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(loop_parity_test)
    glintfx_copy_runtime_dlls_after_build(loop_parity_test)
    add_test(NAME loop_parity_test COMMAND loop_parity_test)
    # RUN_SERIAL: two wall-clock bands (30 capped ticks in 900..1500 ms); same reason as
    # win32_wait_events_test.
    set_tests_properties(loop_parity_test PROPERTIES LABELS consume RUN_SERIAL TRUE)
endif()

# R2D-BATCH B4: draw2d_parity_test.cpp (tests/parity/) is the fourth member of the window_parity_test/
# gl_context_parity_test/loop_parity_test family - ONE file, only-public-API, no-#if, proving the 2D drawing
# layer (gltfx_renderer_2d) draws the same pixels on both systems, through the packaged library boundary. Same
# mechanism as the others: linked against the PUBLIC glintfx::glintfx target, if(WIN32) only here - the Linux
# side of this SAME name is the container fixture the paridade inventory picks up (B5 wires and reads it).
if(WIN32)
    add_executable(draw2d_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/draw2d_parity_test.cpp")
    target_link_libraries(draw2d_parity_test PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(draw2d_parity_test)
    glintfx_copy_runtime_dlls_after_build(draw2d_parity_test)
    add_test(NAME draw2d_parity_test COMMAND draw2d_parity_test)
    set_tests_properties(draw2d_parity_test PROPERTIES LABELS consume)
endif()

# PRESENT-EMPTY-FRAME (D-W8-53, D-W8-54): present_empty_frame_parity_test.cpp (tests/parity/) is the fifth member
# of the same family - ONE file, only-public-API, no-#if, proving that a frame presented with nothing drawn is
# either presented or refused with an ordinary platform_failure, on both systems, through the context, the loop
# and the 2D renderer. Same mechanism as the others: linked against the PUBLIC glintfx::glintfx target,
# if(WIN32) only here - the Linux side of this SAME name is the container fixture the paridade inventory picks
# up. RUN_SERIAL: it shows real top-level windows, and another test window opened in parallel would cover them
# (the same reasoning as win32_first_present_maps_test). _CRT_SECURE_NO_WARNINGS only on THIS target: the test
# reads GLINTFX_EMPTY_FRAME_EXPECT with std::getenv, which MSVC flags as C4996 (an error under /WX), and the
# parity source may not carry an #if to hide it (tests/err_context_test.cpp:160-167 has the same problem).
if(WIN32)
    add_executable(present_empty_frame_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/present_empty_frame_parity_test.cpp")
    target_link_libraries(present_empty_frame_parity_test PRIVATE glintfx::glintfx)
    target_compile_definitions(present_empty_frame_parity_test PRIVATE _CRT_SECURE_NO_WARNINGS)
    glintfx_apply_compile_options(present_empty_frame_parity_test)
    glintfx_copy_runtime_dlls_after_build(present_empty_frame_parity_test)
    add_test(NAME present_empty_frame_parity_test COMMAND present_empty_frame_parity_test)
    set_tests_properties(present_empty_frame_parity_test PROPERTIES LABELS consume RUN_SERIAL TRUE)
endif()

# R2D-SHAPES S2b (docs/plano-fechamento-w8-r19.md, §3 S2b): draw2d_shapes_parity_test.cpp (tests/parity/) is the
# triangle cell of the shape family, the same family as draw2d_parity_test: ONE file, only the public API, no #if.
# The Linux side is the container fixture of this exact name (tests/container/Containerfile, ci.yml); this block
# is the Windows side only.
if(WIN32)
    add_executable(draw2d_shapes_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/draw2d_shapes_parity_test.cpp")
    target_link_libraries(draw2d_shapes_parity_test PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(draw2d_shapes_parity_test)
    glintfx_copy_runtime_dlls_after_build(draw2d_shapes_parity_test)
    add_test(NAME draw2d_shapes_parity_test COMMAND draw2d_shapes_parity_test)
    set_tests_properties(draw2d_shapes_parity_test PROPERTIES LABELS consume)
endif()

# R2D-SPRITE-SHADE H3b-2 (docs/auditoria-api-sprite-shade.md, sec. 2 and 4.2): draw2d_shadow_parity_test.cpp
# (tests/parity/) is the shadow cell of the same family: ONE file, only the public API, no #if. The Linux side is the
# container fixture of this exact name (tests/container/Containerfile, ci.yml); this block is the Windows side only.
if(WIN32)
    add_executable(draw2d_shadow_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/draw2d_shadow_parity_test.cpp")
    target_link_libraries(draw2d_shadow_parity_test PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(draw2d_shadow_parity_test)
    glintfx_copy_runtime_dlls_after_build(draw2d_shadow_parity_test)
    add_test(NAME draw2d_shadow_parity_test COMMAND draw2d_shadow_parity_test)
    set_tests_properties(draw2d_shadow_parity_test PROPERTIES LABELS consume)
endif()

# R2D-CLIP-RECT C3b: draw2d_clip_parity_test.cpp (tests/parity/) is the clip cell of the same family (P1-P10, pixels
# read back). Built on Linux ONLY when GLINTFX_BUILD_PARITY_FIXTURES is ON (default OFF: the CI and the default ctest do
# not see it); the run happens inside the container, never on the live session (GODS_LAWS.md GL-09). On Windows it is
# an ordinary ctest target, as the shadow cell.
option(GLINTFX_BUILD_PARITY_FIXTURES "Build the parity fixtures on Linux for a container run (GL-09)" OFF)
if(WIN32 OR GLINTFX_BUILD_PARITY_FIXTURES)
    add_executable(draw2d_clip_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/draw2d_clip_parity_test.cpp")
    target_link_libraries(draw2d_clip_parity_test PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(draw2d_clip_parity_test)
    glintfx_copy_runtime_dlls_after_build(draw2d_clip_parity_test)
    add_test(NAME draw2d_clip_parity_test COMMAND draw2d_clip_parity_test)
    set_tests_properties(draw2d_clip_parity_test PROPERTIES LABELS consume)
endif()

# R2D-TEXTURE T4b-B2 (D-W8-475 a 480): draw2d_texture_parity_test.cpp (tests/parity/) is the textured cell of the same
# family: the filter of D-W8-305, the projective trapezoid, the attribute of q, the order of textures, the mirrors and
# the tint, in both values of srgb_framebuffer. ONE file, only the public API, no #if. The Linux side is the container
# fixture of this exact name (tests/container/Containerfile, ci.yml); this block is the Windows side only.
if(WIN32)
    add_executable(draw2d_texture_parity_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/draw2d_texture_parity_test.cpp")
    target_link_libraries(draw2d_texture_parity_test PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(draw2d_texture_parity_test)
    glintfx_copy_runtime_dlls_after_build(draw2d_texture_parity_test)
    # glintfx-nested-build: heavy - medido em 72,7 s no job Windows do PR 29 (run 47812400622), acima da regua de pesados de 40 s; trinco por medicao, o mesmo dos demais pesados deste arquivo.
    add_test(NAME draw2d_texture_parity_test COMMAND draw2d_texture_parity_test)
    set_tests_properties(draw2d_texture_parity_test PROPERTIES LABELS consume RESOURCE_LOCK glintfx_nested_build)
endif()

# LOOP-RUN fatia 8, sub-fatia S4 (loop-fix.md sec. S4.6): loop_hidden_
# test is a PAIR OF FILES SHARING ONE NAME - tests/loop_hidden_test.cpp
# here (harness, ShowWindow(SW_MINIMIZE)/IsIconic) and tests/container/
# loop_hidden_test.cpp on the Linux side (plain int main(), xdg_
# toplevel_set_minimized, run as a container fixture). The SAME shape
# two_displays_test already uses, and for the SAME reason (its own
# comment further up this file): the MECHANISM of "hide this window"
# has no common expression across the two systems, while the EFFECT the
# library must produce is identical - so check_test_parity.py pairs
# them by this shared name, with no line in tests/parity_exceptions.txt
# and no alias.
#
# MEASURED 15/09/2026 (reauditoria W7), correcting what this comment
# used to claim: this target DOES link glintfx::glintfx - glintfx_add_
# test() (cmake/GlintfxTest.cmake) links glintfx::glintfx into EVERY
# target it creates, unconditionally, and loop_hidden_test is created
# by glintfx_add_test() a few lines below, same as any other case in
# this file. The form that does NOT link the DLL is win32_facade_pin_
# test's own add_executable() further down, which this target does NOT
# share. What this target actually is, measured: a hybrid - the DLL
# linked (inertly, by glintfx_add_test()) AND window_internal_access::
# get() (declared in the public header, DEFINED only in window_facade.
# cpp, never placed in glintfx.dll's own export table, GODS_LAWS.md
# GL-19) PLUS the sources below recompiled standalone to reach the ONE
# HWND it has to minimize.
# GLINTFX_LIBRARY_STATIC_DEFINE is what makes that hybrid compile
# (without it MSVC raises C4273 "inconsistent dll linkage" for a TU
# that both imports and defines the same symbol, and /WX turns that
# into an error - CI run 34067447918).
#
# Why the hybrid is not a defect, measured by the reauditoria: the
# target links the DLL but uses NOTHING from it - it links clean with
# no unresolved symbol even without the library, and there is no
# duplicate symbol against the static build either; the real import
# table of the linked executable (checked by the actual cl.exe/link.exe
# toolchain, a positive control confirming system libraries DO show up
# there) never lists the dynamic library. So there is exactly ONE copy
# of the global state in this process, not two. check_win32_test_link.
# py's own gate always links glintfx.lib too (the same hybrid a shared
# build produces for real), which is why it catches a symbol collision
# inside this one target (the sole target that defines GLINTFX_LIBRARY_
# STATIC_DEFINE) and nowhere else. Changing this target's own shape to
# match win32_facade_pin_test's add_executable() form is NOT done here
# - it is a separate, measured, not-yet-acted-on item (`LOOP-HIDDEN-
# TEST-FORMA-DO-ALVO`, TODO.md INBOX): reshaping the one target that
# took a whole night to stabilize, at the close of this wave, trades a
# measured-good state for an unmeasured risk.
if(WIN32)
    glintfx_add_test(loop_hidden_test)
    target_include_directories(loop_hidden_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(loop_hidden_test PRIVATE
        # Window and display, the same set win32_facade_pin_test links.
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/display_facade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_facade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
        # Graphics context, the same set win32_iconic_present_test links
        # (its own comment there records the THREE separate rounds of
        # LNK2019 that taught this list what it has to carry).
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_context_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/first_present_map.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_pixel_format_cascade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_extension_loader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/wgl_proc_address.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_adapter_enumeration.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_adapter_match.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/dxcore_gpu_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/gl_device_luid.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_context_facade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_enumeration_facade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_version_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_surface_size_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_memory_facts.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_exclusion.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_seam.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gpu_kind_report.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/memory_separation_kind.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_option_registry.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_option_validation.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_open_only_fixation.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gl_context_desc_validation.cpp"
        # GFX-PRESET (P1-P3): gl_context_facade.cpp expands a preset and reads the power source, and
        # gfx_option_registry.cpp answers the preset rows - the win32 preci stage (LNK2019) is what found
        # that this list has to carry them.
        "${PROJECT_SOURCE_DIR}/src/platform/gl/gfx_preset_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/auto_preset_rule.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/gl/preset_expansion.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/power_source_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/power_status_rule.cpp"
        # The loop itself - the subject of this fixture.
        "${PROJECT_SOURCE_DIR}/src/platform/loop/frame_tick_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/loop/frame_cap_schedule.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/loop/loop_callbacks_validation.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/loop/store_loop_callbacks.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/loop/loop_impl.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/loop/loop_facade.cpp"
        # INPUT-EVENTS: loop_facade.cpp reaches the input roster and the window-input link, so the CI link
        # (run of 893f4376) left 13 LNK2019 on input_step_roster, input_internal_access, window_input_link and
        # window_input. These four units are the ones that define them.
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_facade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step_roster.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_input_link.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input_attachment.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_keyboard.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_mouse.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/system_keyboard_sources.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        # INPUT-EVENTS: the closure the linker asked for on loop_hidden_test once the roster and the window-input
        # link were in (resolved by the linker, unit by unit, until rc 0 on Release).
        "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/key_repeat_schedule.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/keys_down_before_focus.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_state_reader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/missed_key_release.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/modifier_virtual_key.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
        # core/time.cpp is gltfx_now()'s own definition - this fixture
        # reads the monotonic clock directly to measure the hidden
        # stretch, and loop_facade.cpp links it anyway.
        "${PROJECT_SOURCE_DIR}/src/core/err.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/err_code.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/log/severity.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/log/event.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/log/sink.cpp"
    )
    target_compile_definitions(loop_hidden_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_link_libraries(loop_hidden_test PRIVATE user32 shell32 ole32 propsys gdi32 opengl32)
    # RUN_SERIAL TRUE (LOOP-HIDDEN-SERIAL, 06/10/2026): the busy-spin calibration cell measures how many
    # permille of a 500 ms window this process spent on a CPU (GetProcessTimes) and demands >= 800. CI run C
    # 37429569648 measured 593 there, with three software-GL neighbours running under `ctest --parallel 4`
    # on 4 vCPUs and stealing the CPU the calibration assumes it owns (baseline of 67 samples: worst 875).
    # The ruler (800/250), the window (500 ms) and the instrument (GetProcessTimes) are NOT moved (GODS_LAWS.md
    # L-11, L-43): only the condition the ruler presumes is restored, by running this case alone. Hypervisor
    # steal stays invisible from inside and can only fail red, never green (TODO.md INBOX LOOP-HIDDEN-CALIB-STEAL).
    # The Linux twin (tests/container/loop_hidden_test.cpp) is NOT registered here: it runs as a container
    # fixture through exec_fixture.sh, one process per call, never under ctest --parallel.
    set_tests_properties(loop_hidden_test PROPERTIES LABELS unit RUN_SERIAL TRUE)
endif()

# FACADE-PIN, T4/G3 (docs/plano-conserto-fachadas-uaf.md sec. 8/9):
# the Windows counterpart of facade_pin_smoke.cpp (tests/container/,
# T0) - paired by name in tests/parity_aliases.txt. UNLIKE window_
# parity_test/gl_context_parity_test right above, this target does
# NOT link glintfx::glintfx: it needs BOTH the public factories
# (gltfx_display::open()/gltfx_window::open(), exported with
# GLINTFX_API) AND the two internal passkeys display_internal_access::
# get()/window_internal_access::get() (declared in the public header,
# DEFINED only in display_facade.cpp/window_facade.cpp, GODS_LAWS.md
# GL-19 - never placed in glintfx.dll's own export table, so a consumer
# linking against the packaged library can never resolve them).
# win32_facade_pin_test.cpp's own header comment carries the full
# reasoning. Every source below is the WHOLE chain those two public
# handles PIMPL over on Windows, recompiled standalone - the same "no
# CMake/pacote" shape facade_pin_smoke.cpp already uses on the Linux
# side (tests/container/Containerfile, plain g++).
if(WIN32)
    add_executable(win32_facade_pin_test "${CMAKE_CURRENT_SOURCE_DIR}/win32_facade_pin_test.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/display_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_adapter.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_message_route.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/app_user_model_id.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/display_facade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_facade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_state.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_desc_validation.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/text/utf8.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/err.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
        "${PROJECT_SOURCE_DIR}/src/core/err_code.cpp"
        # Units the two facades above call since the input entry (INPUT-EVENTS): time, the input layer
        # that input_facade.cpp needs, and the win32 window input. Without them, the link fails with 12
        # unresolved externals (LNK1120, the Windows Debug run of the #75 wave).
        "${PROJECT_SOURCE_DIR}/src/core/time.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_facade.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step_roster.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_target_table.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/key_repeat_schedule.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_step.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/input_event_sequence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/held_inputs.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/focus_transition.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/motion_coalescer.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/evdev_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/pointer_button_number.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/scan_code_key_usage.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/physical_key_name.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/input/seat_capabilities.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/window/window_input_link.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_input_attachment.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/system_keyboard_sources.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_state_reader.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/modifier_virtual_key.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/key_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/keys_down_before_focus.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/missed_key_release.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_keyboard.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/window_mouse.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/mouse_presence.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_capture.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/pointer_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/device_change_message.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/win32/seat_adapter.cpp"
    )
    target_include_directories(win32_facade_pin_test PRIVATE
        "${PROJECT_SOURCE_DIR}/include"
        "${GLINTFX_GENERATED_INCLUDE_DIR}"
        "${PROJECT_SOURCE_DIR}/src"
    )
    # CI run 34067447918: this target compiles display_facade.cpp/
    # window_facade.cpp/err.cpp/err_code.cpp DIRECTLY (per the FACADE-
    # PIN comment right above this target's own add_executable() call,
    # about THIS target, win32_facade_pin_test - "this target does NOT
    # link glintfx::glintfx" - MEASURED true, 15/09/2026 reauditoria,
    # unchanged by the loop_hidden_test correction further up this
    # file, a DIFFERENT target that DOES link the DLL), so it never
    # inherits glintfx_apply_static_define()'s define the normal way
    # (PUBLIC target_link_libraries propagation - cmake/GlintfxLibrary.
    # cmake). Without it, include/glintfx/platform/window/display.hpp's
    # own GLINTFX_API declarations expand to __declspec(dllimport) (no
    # DLL is ever built here), and MSVC refuses to let the SAME TU both
    # import and DEFINE a symbol - C4273 "inconsistent dll linkage",
    # escalated to a hard error by /WX. Reproduced against the real
    # cl.exe (tools/msvc-container/README.md), fixed the SAME way that
    # README's own "uso do dia a dia" example already documents for a
    # standalone win32/*.cpp compile: this define makes GLINTFX_API
    # expand to nothing, matching that this target never crosses a DLL
    # boundary at all - the ordinary "no DLL, no decoration" case, not a
    # workaround specific to this test.
    target_compile_definitions(win32_facade_pin_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
    target_link_libraries(win32_facade_pin_test PRIVATE glintfx_test_harness user32 shell32 ole32 propsys)
    glintfx_apply_compile_options(win32_facade_pin_test)
    glintfx_copy_runtime_dlls_after_build(win32_facade_pin_test)
    add_test(NAME win32_facade_pin_test COMMAND win32_facade_pin_test)
    set_tests_properties(win32_facade_pin_test PROPERTIES LABELS consume)
endif()

# Facade export-boundary gate (CI run 34067447918, commit ddd40b3):
# win32_facade_pin_test right above recompiled display_facade.cpp/
# window_facade.cpp/err.cpp/err_code.cpp directly, without linking
# glintfx::glintfx and without GLINTFX_LIBRARY_STATIC_DEFINE - C4273
# "inconsistent dll linkage" on the real cl.exe, invisible on GCC/Clang
# (this file's own comment on win32_facade_pin_test explains why) and
# invisible on THIS machine (the target is if(WIN32)-guarded, so it did
# not even exist here to warn about anything). This gate is a
# STRUCTURAL read of this very file - no compile, no Windows, no MSVC
# needed - so it catches the next occurrence of the same mistake on the
# machine that writes it, not only on the server five minutes later.
# Registered WITHOUT a platform guard (GODS_LAWS.md GL-04): it reads
# text, builds nothing.
find_program(GLINTFX_PYTHON3_EXECUTABLE NAMES python3 python REQUIRED)

# RNG-COMPILED-FN (TODO.md W9-D, GL-20/GL-40): the generator functions are compiled into
# glintfx_library (GLINTFX_API), and the headers keep their header-only copies under the inline
# namespace rng_header_only. rng_exports_test calls the public functions through the library with
# literal values. rng_mode_mix_test links one header-only object next to the library: the two modes
# give the same numbers and the same state. The symbol gates (tools/check_rng_exports.py) prove the
# exports with nm; the Windows twins rng_export_symbols_win_test and rng_mode_symbols_win_test are
# registered under if(WIN32), next to exports_win_test (GL-04: same behaviour, proven on each side).
add_test(NAME rng_selftest_symbols COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_rng_exports.py" --selftest)
set_tests_properties(rng_selftest_symbols PROPERTIES LABELS selftest)
if(UNIX)
    add_test(NAME rng_export_symbols_test COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_rng_exports.py" "$<TARGET_FILE:glintfx_library>")
    set_tests_properties(rng_export_symbols_test PROPERTIES LABELS consume)
    # The header-only gate reads rng_header_only_exe, which links only the header-only object and
    # no library: a compiled definition there is a real leak. rng_mode_mix_test links the static
    # archive on purpose, so its compiled names are not a leak and are not gated.
    add_test(NAME rng_mode_symbols_test COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_rng_exports.py" --header-only
        "$<TARGET_FILE:rng_header_only_exe>")
    set_tests_properties(rng_mode_symbols_test PROPERTIES LABELS consume)
endif()

add_test(
    NAME facade_export_boundary_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_facade_export_boundary.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(facade_export_boundary_test PROPERTIES LABELS consume)

add_test(
    NAME facade_export_boundary_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_facade_export_boundary.py" --selftest
)
set_tests_properties(facade_export_boundary_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# PUBLIC-UTF8-CHECK (W9, AC4): the single-home gate for the UTF-8 atoms, on the real tree, and its
# own selftest over five temporary trees (ADENDO 1).
add_test(
    NAME utf8_single_source_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_utf8_single_source.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(utf8_single_source_test PROPERTIES LABELS unit)

add_test(
    NAME utf8_single_source_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_utf8_single_source.py" --selftest
        "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(utf8_single_source_selftest PROPERTIES LABELS "selftest;ferramenta_ci" RESOURCE_LOCK glintfx_build_dir)

# IMG-HOSTILE-KIT (TODO.md; GODS_LAWS.md GL-20, GL-40): the hostile sweep harness, run over
# the committed kit, and the kit verifier. The verifier reads text only (the .inc and the
# manifests), decodes every PNG on its own path and never imports the generator, so it runs on
# every target without a compiler or a window. Registered without a platform guard.
glintfx_add_test(hostile_sweep_test)

add_test(
    NAME hostile_kit_check_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/hostile_kit_check.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(hostile_kit_check_test PROPERTIES LABELS consume)

add_test(
    NAME hostile_kit_check_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/hostile_kit_check.py" --selftest
)
set_tests_properties(hostile_kit_check_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# IMG-INFLATE, commit 1 (TODO.md; GODS_LAWS.md GL-20 red first): the bit reader and the canonical
# Huffman table of the pure inflate. Each test compiles the src/compression translation units it
# proves (they are not exported), the same shape as quad_vertices_test.
glintfx_add_test(inflate_bit_reader_test)
target_include_directories(inflate_bit_reader_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

glintfx_add_test(inflate_huffman_table_test)
target_include_directories(inflate_huffman_table_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(inflate_huffman_table_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/compression/huffman_decode.cpp"
)

# IMG-INFLATE, commits 2 and 3 (TODO.md; GODS_LAWS.md GL-20 red first): the pure inflate units, shared by
# every test that proves them (they are not exported), the same shape as quad_vertices_test.
set(GLINTFX_INFLATE_UNITS
    "${PROJECT_SOURCE_DIR}/src/compression/huffman_decode.cpp"
    "${PROJECT_SOURCE_DIR}/src/compression/inflate_block_header.cpp"
    "${PROJECT_SOURCE_DIR}/src/compression/inflate_codes.cpp"
    "${PROJECT_SOURCE_DIR}/src/compression/inflate_dynamic_header.cpp"
    "${PROJECT_SOURCE_DIR}/src/compression/inflate_dynamic_tables.cpp"
    "${PROJECT_SOURCE_DIR}/src/compression/inflate_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/compression/adler32.cpp"
    "${PROJECT_SOURCE_DIR}/src/compression/zlib_envelope.cpp"
    "${PROJECT_SOURCE_DIR}/src/compression/inflate_begin.cpp"
)

glintfx_add_test(inflate_blocks_test)
target_include_directories(inflate_blocks_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(inflate_blocks_test PRIVATE ${GLINTFX_INFLATE_UNITS})

glintfx_add_test(inflate_zlib_test)
target_include_directories(inflate_zlib_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(inflate_zlib_test PRIVATE ${GLINTFX_INFLATE_UNITS})

glintfx_add_test(inflate_kit_test)
target_include_directories(inflate_kit_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(inflate_kit_test PRIVATE ${GLINTFX_INFLATE_UNITS})

glintfx_add_test(inflate_hostile_sweep_test)
target_include_directories(inflate_hostile_sweep_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(inflate_hostile_sweep_test PRIVATE ${GLINTFX_INFLATE_UNITS})

glintfx_add_test(inflate_no_alloc_test)
target_include_directories(inflate_no_alloc_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(inflate_no_alloc_test PRIVATE ${GLINTFX_INFLATE_UNITS})

# IMG-PNG-CHUNKS, commit 1 (TODO.md; GODS_LAWS.md GL-20): the CRC-32 that the PNG chunk walk uses.
glintfx_add_test(crc32_test)
target_include_directories(crc32_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(crc32_test PRIVATE "${PROJECT_SOURCE_DIR}/src/compression/crc32.cpp")

# IMG-PNG-CHUNKS, commit 1 (decision D-WP1-0165): the test-side PNG builder, anchored to the kit's CRCs.
glintfx_add_test(png_chunk_builder_test)

# IMG-PNG-CHUNKS, commit 1 (decision D-WP1-0166): the internal units of the chunk walk. The walk tests link
# these and NOT the .cpp that defines the public functions, so they prove the walk alone.
set(GLINTFX_PNG_UNITS
    "${PROJECT_SOURCE_DIR}/src/compression/crc32.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_frame.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_ihdr.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_plte.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_walk.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_walk_apply.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_colour_decide.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_transparency.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_text_keyword.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_text_chunks.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_phys.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_colour_chunks.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_background.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_animation.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_ancillary.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_remember_chunk.cpp"
)

glintfx_add_test(png_chunk_walk_test)
target_include_directories(png_chunk_walk_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(png_chunk_walk_test PRIVATE ${GLINTFX_PNG_UNITS})

glintfx_add_test(png_transparency_gate_test)
target_include_directories(png_transparency_gate_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(png_transparency_gate_test PRIVATE ${GLINTFX_PNG_UNITS})

glintfx_add_test(png_ihdr_test)
target_include_directories(png_ihdr_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(png_ihdr_test PRIVATE ${GLINTFX_PNG_UNITS})

glintfx_add_test(png_ancillary_test)
target_include_directories(png_ancillary_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(png_ancillary_test PRIVATE ${GLINTFX_PNG_UNITS})

glintfx_add_test(png_color_test)
target_include_directories(png_color_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(png_color_test PRIVATE ${GLINTFX_PNG_UNITS})

glintfx_add_test(png_text_test)
target_include_directories(png_text_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(png_text_test PRIVATE ${GLINTFX_PNG_UNITS})

# IMG-PNG-CHUNKS, commit 3: the public readers (image/png_info.hpp). They link the library, not the units.
glintfx_add_test(png_read_options_test)
glintfx_add_test(png_info_test)
set(glintfx_png_sweep_shards 6)
glintfx_add_test(png_hostile_sweep_shard_union_test)
target_link_libraries(png_hostile_sweep_shard_union_test PRIVATE glintfx_png_decode_kit)
target_compile_definitions(png_hostile_sweep_shard_union_test PRIVATE GLINTFX_PNG_SWEEP_SHARDS=${glintfx_png_sweep_shards})

# The sweep runs in GLINTFX_PNG_SWEEP_SHARDS ctest entries (png_hostile_sweep_test_shard_<i>). Each one sweeps a
# contiguous, near-equal share of the VARIANTS of the fixture universe, chosen by --shard=i/N (see
# harness/png_sweep_shard.hpp). Two Windows Debug jobs run them three by three (ci.yml, windows-debug-varredura);
# every other job runs all of them.
glintfx_add_test_executable(png_hostile_sweep_test)
target_link_libraries(png_hostile_sweep_test PRIVATE glintfx_png_decode_kit)
target_compile_definitions(png_hostile_sweep_test PRIVATE GLINTFX_PNG_SWEEP_SHARDS=${glintfx_png_sweep_shards})
# D-WP1-0187 adendo (decision of the CTO, 04/12/2026), rule 4 of the project (precedent seletor_selftest): the
# sweep covers every fixture whole, with no exclusion by size and no sampled offset, under the sanitizers too.
# TIMEOUT 1200 = 3 x 392.87 s under ASan+UBSan, rounded up to multiples of 30 s (54.41 s in Release); both
# measured alone on the queue, with the decode calls in place. Half of it is 600 s, above both measures.
math(EXPR glintfx_png_sweep_last "${glintfx_png_sweep_shards} - 1")
foreach(glintfx_png_sweep_shard RANGE ${glintfx_png_sweep_last})
    add_test(NAME png_hostile_sweep_test_shard_${glintfx_png_sweep_shard}
             COMMAND png_hostile_sweep_test --shard=${glintfx_png_sweep_shard}/${glintfx_png_sweep_shards}
                     every_cut_and_byte_swap_ends_in_success_or_refusal)
    set_tests_properties(png_hostile_sweep_test_shard_${glintfx_png_sweep_shard}
                         PROPERTIES LABELS unit TIMEOUT 1200)
endforeach()
glintfx_add_test(png_read_no_alloc_test)

# IMG-PNG-LOAD (D-WP1-0202): the one-call forms, written out one by one, not in a foreach (the citation gate
# reads glintfx_add_test(<name>) literally). Each one counts the requests of the global operator new, so
# harness/png_alloc_counter.cpp is linked into both and into stdin_bytes_alloc_probe (see the headers of both files).
glintfx_add_test(png_decode_owned_test)
target_sources(png_decode_owned_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/harness/png_alloc_counter.cpp")
glintfx_add_test(png_load_file_test)
target_sources(png_load_file_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/harness/png_alloc_counter.cpp")

# IMG-PNG, commit 2: the internal pieces of the decode (unit tests; the public readers come in commit 3).
set(GLINTFX_DECODE_UNITS
    "${PROJECT_SOURCE_DIR}/src/image/png_byte_count.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_unfilter.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_expand.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_scratch.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_idat_source.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_inflate_map.cpp"
)
# Written out one by one, not in the foreach: the citation gate's name inventory reads glintfx_add_test(<name>)
# literally (D-WP1-0196; PORTAO-CITACOES-CEGO-FOREACH). The loop only wires targets.
glintfx_add_test(png_byte_count_seam_test)
glintfx_add_test(png_unfilter_unit_test)
glintfx_add_test(png_expand_unit_test)
glintfx_add_test(png_scratch_unit_test)
glintfx_add_test(png_idat_source_unit_test)
glintfx_add_test(png_inflate_map_unit_test)
foreach(glintfx_png_decode_unit IN ITEMS png_byte_count_seam_test png_unfilter_unit_test png_expand_unit_test png_scratch_unit_test png_idat_source_unit_test png_inflate_map_unit_test)
    target_include_directories(${glintfx_png_decode_unit} PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(${glintfx_png_decode_unit} PRIVATE ${GLINTFX_DECODE_UNITS})
endforeach()

# IMG-PNG decode (ordem 2.2, decision D-WP1-0187). The kit (343 records of tests/fixtures/png_decode/) is
# one static library, compiled once; the twelve decode tests link it. The work test also compiles the decode
# core, because its internal work counter is hidden by the library's visibility (P-06).
add_library(glintfx_png_decode_kit STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/harness/png_decode_kit.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/harness/png_decode_check.cpp")
# The kit is not a test executable: it gets the same standard, warnings and sanitizer flags a test gets (C++23).
glintfx_apply_compile_options(glintfx_png_decode_kit)
target_include_directories(glintfx_png_decode_kit PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(glintfx_png_decode_kit PUBLIC glintfx::glintfx)

# Written out one by one, not in a foreach: the citation gate's name inventory reads glintfx_add_test(<name>)
# literally (review N1, I1; D-WP1-0196).
glintfx_add_test(png_decode_sizes_test)
target_include_directories(png_decode_sizes_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_decode_sizes_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_decode_arguments_test)
target_include_directories(png_decode_arguments_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_decode_arguments_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_image_data_test)
target_include_directories(png_image_data_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_image_data_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_stride_test)
target_include_directories(png_stride_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_stride_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_texture_view_test)
target_include_directories(png_texture_view_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_texture_view_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_decode_no_alloc_test)
target_include_directories(png_decode_no_alloc_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_decode_no_alloc_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_decode_parity_test)
target_include_directories(png_decode_parity_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_decode_parity_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_depth_scale_test)
target_include_directories(png_depth_scale_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_depth_scale_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_decode_label_test)
target_include_directories(png_decode_label_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_decode_label_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_decode_concurrent_test)
target_include_directories(png_decode_concurrent_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_decode_concurrent_test PRIVATE glintfx_png_decode_kit)
glintfx_add_test(png_walk_parity_test)
target_include_directories(png_walk_parity_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(png_walk_parity_test PRIVATE glintfx_png_decode_kit)

set(GLINTFX_DECODE_CORE_UNITS
    "${PROJECT_SOURCE_DIR}/src/image/png_decode_core.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_decode_rows.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_decode_destination.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_decode_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_overlap.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_colour_decide.cpp")
glintfx_add_test(png_decode_work_test)
target_include_directories(png_decode_work_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(png_decode_work_test PRIVATE ${GLINTFX_PNG_UNITS} ${GLINTFX_INFLATE_UNITS} ${GLINTFX_DECODE_UNITS} ${GLINTFX_DECODE_CORE_UNITS})
target_link_libraries(png_decode_work_test PRIVATE glintfx_png_decode_kit)

# IMG-PNG-CHUNKS, png_read_no_alloc_test (WINFIX): the refusal test injects bad_alloc through the operator new
# of THIS executable. In a shared build the reader and gltfx_err live in the DLL, whose operator new is the
# CRT's, so the injected failure never reached err_context and the Windows leg saw a context that the Linux leg
# did not. The reader and err are therefore compiled INTO this executable, as loop_hidden_test and
# win32_facade_pin_test already do, and GLINTFX_LIBRARY_STATIC_DEFINE keeps GLINTFX_API from becoming dllimport
# in this TU (C4273). The mechanism now matches the static leg; the observable behaviour is the same on both.
target_sources(png_read_no_alloc_test PRIVATE
    ${GLINTFX_PNG_UNITS} ${GLINTFX_INFLATE_UNITS} ${GLINTFX_DECODE_UNITS} ${GLINTFX_DECODE_CORE_UNITS}
    "${PROJECT_SOURCE_DIR}/src/image/png_read_info.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_read_color.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_read_text.cpp"
    "${PROJECT_SOURCE_DIR}/src/image/png_read_refusal.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/err.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/err_code.cpp")
target_include_directories(png_read_no_alloc_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(png_read_no_alloc_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

glintfx_add_test(adler32_test)
target_include_directories(adler32_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(adler32_test PRIVATE ${GLINTFX_INFLATE_UNITS})

# Header hygiene gate (HDR-HYGIENE-FIX, reproving HDR-HYGIENE): proves
# a public header still compiles and behaves after hostile system
# headers are included first (sys/sysmacros.h on Linux, windows.h
# without NOMINMAX/WIN32_LEAN_AND_MEAN on Windows). See the
# CONTRACT comment at the top of header_hygiene_test.cpp.
glintfx_add_test(header_hygiene_test)

# Header hygiene COVERAGE gate (HDR-HYGIENE-FIX-2): proves the
# "every *.hpp under include/glintfx/ has a literal #include line in
# header_hygiene_test.cpp" contract mechanically, instead of trusting
# a human to read the comment at the top of that file - the previous
# version of that comment made exactly that claim and nothing ever
# enforced it (see tests/tools/check_hygiene_coverage.py's own header
# for the declared generated-header limitation).
#
# Ported from POSIX sh to python3 and registered WITHOUT an if(UNIX)
# guard (GODS_LAWS.md GL-04, decisao do lider de 02/09/2026: "O
# comportamento deve ser igual em qualquer OS" - the sh version's
# if(UNIX) guard meant nobody checked header hygiene coverage on
# Windows at all). Same GLINTFX_PYTHON3_EXECUTABLE discovery
# check_dep_zero_trace.py's own registration already uses further
# below in this file - find_program() is idempotent across repeated
# calls with the same cache variable, so this second call costs
# nothing and lets this section stand on its own.
find_program(GLINTFX_PYTHON3_EXECUTABLE NAMES python3 python REQUIRED)

add_test(
    NAME hygiene_coverage_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_hygiene_coverage.py"
        "${PROJECT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/header_hygiene_test.cpp"
)
set_tests_properties(hygiene_coverage_test PROPERTIES LABELS consume)

add_test(
    NAME hygiene_coverage_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_hygiene_coverage.py" --selftest
)
set_tests_properties(hygiene_coverage_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# SPDX header coverage gate (GODS_LAWS.md GL-08: publico no GitHub,
# AGPL-3.0-or-later, com a permissao §7 para o kit Steamworks). Ported
# from POSIX sh (tests/tools/check_spdx.sh, invoked
# directly by the ubuntu-only "leis" job in .github/workflows/ci.yml,
# never registered here nor exercised on any other platform) to
# python3 and registered here, WITHOUT an if(UNIX) guard, for the same
# GL-04 reason as hygiene_coverage_test immediately above - this makes
# it run inside the SAME ctest invocation the linux and windows CI
# jobs already execute on all five platforms. See tests/tools/
# check_spdx.py's own header for GATE-SPDX-UNTRACKED, the coverage fix
# this port also carries (untracked files are now scanned too, not
# only `git ls-files`). The direct `sh tests/tools/check_spdx.sh`
# steps in the "leis" job are removed in the same fatia (redundant
# once this ctest case covers all five platforms, and the script
# itself is deleted).
add_test(
    NAME spdx_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_spdx.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(spdx_test PROPERTIES LABELS consume)

add_test(
    NAME spdx_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_spdx.py" --selftest
)
set_tests_properties(spdx_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# EXTRACT-FIXTURE-RECIPE (INPUT-EVENTS distro order F1, D4 emended on 25/12/2026): the extractor copies, verbatim,
# the build subcommands of the fixture targets out of tests/container/Containerfile (the Fedora recipe, unchanged).
# Its own --selftest: positive on the real Containerfile, missing target, duplicated target, empty target list and
# empty scan. Runs on the host, without a window, compiler or image.
add_test(
    NAME extract_fixture_recipe_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/extract_fixture_recipe.py" --selftest
)
set_tests_properties(extract_fixture_recipe_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Seletor unico do espelho e do CI (EFIC-SELETOR, lote de eficacia, D-W8-1231): autoteste da classificacao
# (tools/ci/seletor.py) sobre repositorios git temporarios sob TMPDIR. So biblioteca padrao (GL-07 do projeto).
# Sem PASS_REGULAR_EXPRESSION e sem expect_exit_and_line: o codigo de saida conta.
#
# glintfx-nested-build: heavy - o --selftest cria repositorios git e dezenas de subprocessos git (um por caso) e mediu 60,4 s no Windows compartilhado (rodada 45936134734, 27/11/2026), acima da regua de 40 s do ctest_aggregate.py; trinco por MEDICAO, na mesma forma do layers_selftest (custo de sistema de arquivos e de processos, nao build aninhado). O trinco serializa o seletor com os pesados, que e' a disputa de nucleos que a regua quer evitar.
# TIMEOUT 210 = regra 4 (3 x 60,4 = 181,2, arredondado para cima em multiplos de 30 s; ctest_p1_compare.py). Com 120, a duracao medida ja passava de TIMEOUT/2: sem folga.
add_test(
    NAME seletor_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/seletor_selftest.py" --selftest
)
set_tests_properties(seletor_selftest PROPERTIES LABELS "selftest;ferramenta_ci" RESOURCE_LOCK glintfx_nested_build TIMEOUT 210)

# CI-TEXTO-LEVE (parte paridade, GL-40): filtro do produtor do inventario de paridade (tools/ci/inventario_paridade.py).
# Num pedido so de texto o `ctest -N` traz o diagnostico de executavel ausente; o filtro so tira esse diagnostico.
add_test(
    NAME inventario_paridade_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/inventario_paridade_selftest.py" --selftest
)
set_tests_properties(inventario_paridade_selftest PROPERTIES LABELS "selftest;ferramenta_ci" TIMEOUT 60)

# W8 deep verification C7-1 (D-W8-2025; AUDITORIAS.md chapter 7; the leader's answer of 20/11/2026):
# no tracked text file names the home folder of a person's machine. Rule A reads the home of whoever
# runs the gate, rule B the shape /home/<name>/ and /Users/<name>/ outside a closed list of stand-ins;
# nothing of one machine is written in the gate (see its header). Python pure, both systems.
add_test(
    NAME machine_paths_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_machine_paths.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(machine_paths_test PROPERTIES LABELS consume)

add_test(
    NAME machine_paths_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 12 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_machine_paths.py" --selftest
)
set_tests_properties(machine_paths_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# NOEXCEPT-ALLOC-B8 fatia F6 (GODS_LAWS.md GL-22 do projeto: "nenhuma
# excecao cruza a API publica"; docs/api-conventions.md R3; ESCOPO.md
# Decisao 8/9/13). Promovido de /var/tmp/builds/claude-1000/varredura-
# noexcept/varre_noexcept.py (a regua ja calibrada, 17/09/2026) para
# tests/tools/check_noexcept_alloc.py - o portao que impede a familia
# de defeitos consertada pelas fatias F1 a F5 de voltar: alocar dentro
# de funcao `noexcept` sem `try` eficaz, mata o processo do consumidor
# sob falta de memoria. Registrado SEM guarda de sistema, mesmo motivo
# de spdx_test acima: roda no MESMO ctest que os cinco alvos ja
# executam. Ver o cabecalho de check_noexcept_alloc.py para as duas
# familias (A = so Windows em depuracao, catraca; B = cinco sistemas,
# bloqueante) e o que a regua NAO ve.
add_test(
    NAME noexcept_alloc_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_noexcept_alloc.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(noexcept_alloc_test PROPERTIES LABELS consume)

add_test(
    NAME noexcept_alloc_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_noexcept_alloc.py" --selftest
)
set_tests_properties(noexcept_alloc_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Vendor purity gate (GODS_LAWS.md GL-07 EXCECAO No 1: third_party/
# khronos/ e a UNICA excecao de glintfx a lei de dependencia zero).
# PORTED from POSIX sh (tests/tools/check_vendor_purity.sh, invoked
# directly by the ubuntu-only "leis" job in .github/workflows/ci.yml,
# never registered here nor exercised on any other platform) to
# python3 and registered here WITHOUT a system guard, same GL-04 reason
# as spdx_test immediately above - this makes it run inside the SAME
# ctest invocation the linux and windows CI jobs already execute on
# all five platforms. See tests/tools/check_vendor_purity.py's own
# header for GATE-TREE-PARITY-NEWLINE, the enumeration-safety fix this
# port also carries (os.walk() instead of a newline-joined `find`
# listing), and for why khronos_vendor_files.sh (the shell library
# this gate used to source) is deleted in the same fatia rather than
# kept for zero remaining consumers. The direct
# `sh tests/tools/check_vendor_purity.sh` steps in the "leis" job are
# removed in the same fatia (redundant once this ctest case covers all
# five platforms, and the script itself is deleted).
add_test(
    NAME vendor_purity_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_vendor_purity.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(vendor_purity_test PROPERTIES LABELS consume)

add_test(
    NAME vendor_purity_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_vendor_purity.py" --selftest
)
set_tests_properties(vendor_purity_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Public name collision gate (docs/api-conventions.md R6; TODO.md
# "Desvios", 25/08/2026 achado: "a auditoria de colisao de nomes
# publicos usa LISTA CURADA, nao varredura do sistema real"). Replaces
# trusting a hand-typed name list with a mechanical scan: every name
# check_public_name_collision.py's own enumerate_names_in_text() finds
# under PROJECT_SOURCE_DIR/include, checked against every "#define" the
# compiler's OWN system search path (discovered live via
# `${cxx} -E -Wp,-v -xc++ -`, never a hardcoded /usr/include) actually
# contains.
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04, decisao do lider: "O
# comportamento deve ser igual em qualquer OS"): PORTED from POSIX sh +
# tests/tools/enumerate_names.awk (a separate scratch file the sh
# version wrote at runtime) to a single python3 file that reimplements
# the five awk extraction rules natively - enumerate_names.awk is
# DELETED in this same fatia, now orphaned.
#
# REVISADO em 04/09/2026 (retorno do orquestrador sobre a primeira
# versao desta fatia): a versao anterior escondia o MSVC atras de
# `if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")`, com um
# `message(STATUS ...)` no `else()` que so aparece no log de
# configuracao - nenhum inventario de teste (`ctest -N`) o enxergava,
# e a ausencia nao era CONTADA em lugar nenhum que uma maquina possa
# ler. Corrigido seguindo o PRECEDENTE da casa (commit ed14ba2, "nome
# hostil inviavel no Windows vira ausencia DECLARADA, nao pulo
# silencioso", tests/tools/check_spdx.py): os dois testes sao
# registrados INCONDICIONALMENTE, nas cinco plataformas, recebendo
# CMAKE_CXX_COMPILER_ID como terceiro argumento; e' o proprio script
# (ver seu cabecalho, gcc_frontend_discovery_available()) quem decide,
# em tempo de execucao, se o mecanismo GCC-frontend (`-E -Wp,-v -xc++`,
# `-E -dM -xc++`) esta disponivel - no MSVC nao esta, e o script
# imprime a contagem (1 caso, 0 exercido, 1 declarado nao aplicavel,
# com o motivo e a cobertura equivalente) e sai com codigo 0, em vez de
# desaparecer do `ctest -N`.
#
# GLINTFX_PYTHON3_EXECUTABLE: cached find_program() result, already
# resolved earlier in this file (hygiene_coverage_test's own
# registration above) - find_program() is idempotent across repeated
# calls with the same cache variable, so it is not re-called here.
# glintfx-nested-build: heavy - monta um CMake + Ninja/MSVC inteiro num diretorio temporario (310,66 s serial no Windows compartilhado, run 36202987723, medido pelo CTO com o TIMEOUT de 900 s da epoca; TIMEOUT 1230 desde EMBED-WIN-TIMEOUT); trinco PROVISORIO, vira `PROCESSORS n` medido na etapa 3 da A5 (gemeo Windows do I1, GL-04)
add_test(
    NAME public_name_collision_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_public_name_collision.py"
        "${PROJECT_SOURCE_DIR}/include"
        "${CMAKE_CXX_COMPILER}"
        "${CMAKE_CXX_COMPILER_ID}"
)
set_tests_properties(public_name_collision_test PROPERTIES LABELS consume RESOURCE_LOCK glintfx_nested_build)

# TIMEOUT override, MEASURED not guessed (GODS_LAWS.md L-11/L-44, achado
# real de 06/09/2026, CI run 34033291326): this test had been inheriting
# the SUITE-WIDE 120s default (cmake/GlintfxTest.cmake's own
# glintfx_set_default_test_timeout(), sized for lightweight unit tests
# and the standalone-CMake-project consumption gates, "a legitimate run
# finishes in a small fraction of it") until it timed out for the first
# time on "Windows - estatico". Before touching the number, the nine
# PRECEDING green runs of that same job were pulled from the server
# (`gh run view --job <id> --log`, never estimated) and their own
# "FASE" block (check_public_name_collision.py's own INSTRUMENT-PNC)
# compared: "nomes publicos" (178), "diretorios de sistema" (9) and
# "arquivos encontrados" (6217, ~389MB read) were IDENTICAL across all
# nine - this project's own public API had not grown since the SEVENTH
# run back, so the work this gate does had not grown either. The total
# test time across those nine identical-workload runs still ranged
# 51.26s-100.62s (mean ~67.4s) - variance close to 2x with ZERO change
# in what was being measured, the same executor-I/O intermittency
# BATCH-PARITY-WIN already named in check_public_name_collision.py's own
# header on 05/09/2026, not a regression proportional to this library's
# growth (the diagnostic this project's own precedent - a process spent
# per swept item - would call for instead, and does not apply here: this
# gate was already a single batched invocation before this finding).
# 100.62s already used 84% of the 120s default before the run that
# finally crossed it; 300s restores roughly the SAME headroom ratio the
# suite-wide default gives lighter tests, over the measured worst case,
# without guessing a number nobody ran.
#
# SECOND TIMEOUT override, 300s -> 900s (GODS_LAWS.md L-44/L-45, second
# CROSS-CHECK job-lead request, 08/09/2026, CI run 34271655070 job
# "Windows - compartilhado", ***Timeout 300.06 sec). Before touching the
# number again, four of the most recent runs (34248155435, 34237420599,
# 34228668830, 34271655070) were pulled (`gh run view --job <id> --log`,
# never estimated) across BOTH Windows jobs, not just the one that had
# been measured above - the 06/09/2026 finding only sampled "Windows -
# estatico" ("that same job", see above), so the suspicion that the 300s
# ceiling had never been exercised against "Windows - compartilhado" was
# correct, and the gap was real, not assumed:
#
#   Windows - compartilhado: 61.39s, 271.18s, 59.69s, ***Timeout 300.06s
#   Windows - estatico:      85.57s, 71.13s,  187.79s, 59.51s
#
# The measured worst case (uncensored - the 300.06s timeout is a killed
# process, not a true completion time, and is excluded from this number)
# climbed from 100.62s (06/09/2026, "estatico" only) to 271.18s
# ("compartilhado", run 34237420599) - both Windows jobs got slower, and
# "compartilhado" crossed the 300s ceiling outright. This is the SAME
# executor-I/O intermittency already named above (BATCH-PARITY-WIN) and
# not a hang: the same job/run (34271655070) shows OTHER lightweight
# consume tests that normally finish in well under a second stretching to
# tens of seconds in that one run alone (dep_zero_selftest 25.39s,
# rslt_precondition_test 8.86s, pkgconfig_validate_test 63.43s - all
# PASSED, none timed out) - a single slow run hitting many unrelated
# tests is the signature of a contended shared runner, not this one
# script waiting on something that never arrives. A dedicated sweep of
# every `LABELS consume` test's measured time across these same 8 job
# logs (most apply to a Windows job; the other handful are Unix-only or
# Linux-side twins, e.g. `visibility_test`/`pkgconfig_test`) found
# exactly ONE test within 20% of its own ceiling: this one - no other
# consume test needed its timeout touched.
#
# 900s keeps roughly the SAME ~3x headroom ratio over the new measured
# worst case (271.18s) that 300s kept over the old one (100.62s ->
# 300s is ~2.98x); it is not sized against the 300.06s timeout itself,
# since that number is censored (the process was killed mid-run, not
# measured to completion).
#
# THIRD TIMEOUT override, 900s -> 1230s (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep are
# written at embed_win_test): rule 4 of docs/plano-ci-split-per-os.md 4.8 over the worst
# completed time. That is 400.79 s ("Windows - estatico", run 37515318202, the value
# check_ctest_parallel_policy.py's MEASURED_HEAVY already recorded, re-read from that run's log);
# the thirteen runs 38177249612 to 38672501272 went up to 351.15 s ("Windows - Debug", run
# 38672501272). 400.79 s is above a third of 900 s; 3 x 400.79 = 1202.37 -> 1230 s.
set_tests_properties(public_name_collision_test PROPERTIES TIMEOUT 1230)

add_test(
    NAME public_name_collision_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_public_name_collision.py" --selftest
        "${CMAKE_CXX_COMPILER}" "${CMAKE_CXX_COMPILER_ID}"
)
set_tests_properties(public_name_collision_selftest PROPERTIES LABELS selftest)

# Visibility test: only makes sense with dynamic symbols (.so) and the
# Unix `nm -D` tool. Windows now has its OWN parity script instead of
# being left unproven: EXPORTS-PARITY-WIN (05/09/2026) added
# tools/ci/check-exports-win.ps1 (dumpbin /exports against the real
# glintfx.dll), registered in the `windows` CI job next to
# check-dep-zero-win.ps1 (DEPZERO-PARITY-WIN) and
# check-port-privacy-win.ps1 (PORT-PRIVACY-WIN) - the same
# different-mechanism/same-coverage split GODS_LAWS.md GL-04 asks for.
#
# MEASURED, not assumed (the reasoning lives in that script's own
# header): the leak this test guards against - two libstdc++ internals
# escaping the shared object, ABI-STDLIB-LEAK - CANNOT recur on Windows
# through the same causal chain. A PE export table is OPT-IN: nothing
# leaves the binary without an explicit __declspec(dllexport) or a .def
# entry, the exact inverse of ELF, whose export-everything default is
# what the original leak exploited (libstdc++'s own headers stamp
# visibility("default") on std::basic_string, and an explicit attribute
# beats the -fvisibility=hidden preset). Microsoft's STL headers stamp
# no such thing, and `grep -rn '__declspec(dll' src/ include/` finds
# NOTHING in this tree - GLINTFX_API, via generate_export_header(), is
# the only source of dllexport here. The Windows script exists anyway,
# and reproves any future regression against the real binary, because
# "impossible by construction" is a claim that has to keep being
# measured (GODS_LAWS.md L-36).
if(BUILD_SHARED_LIBS AND UNIX)
    add_test(
        NAME visibility_test
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_exports.sh" "$<TARGET_FILE:glintfx_library>"
    )
    set_tests_properties(visibility_test PROPERTIES LABELS consume)

    # PARITY-GATE: check_exports.sh nunca tinha --selftest proprio,
    # enquanto o irmao Windows (tools/ci/check-exports-win.ps1) ja
    # tinha - o achado exato que o gate de paridade (tests/tools/
    # check_test_parity.py) pegou e nao pode excetuar (EXPORTS-PARITY-
    # WIN, o item que cobriria, esta Concluido). Os quatro controles
    # agora vivem em check_exports.sh (--selftest), espelhando
    # Invoke-SelfTest do lado Windows - ver tests/parity_aliases.txt.
    add_test(
        NAME visibility_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_exports.sh" --selftest
    )
    set_tests_properties(visibility_selftest PROPERTIES LABELS selftest)
endif()

# LIB-NO-UNDEF gate (GODS_LAWS.md L-36/GL-40, TODO.md): the OPPOSITE
# direction of visibility_test above - read tests/tools/check_no_undef_
# glintfx.py's own header for the real defect this closes (commit
# 8eb7d73: compound_match.cpp called four structural_* functions plus
# attribute_selector_holds() whose .cpp files had been added to the
# TEST targets only, never to glintfx_library's own target_sources() -
# the .so linked and shipped anyway, silently, with five glintfx::
# symbols left dynamically undefined; the 88-case suite stayed green
# because it recompiles the sources a second time inside each test
# binary instead of linking against the shipped library). visibility_
# test scans DEFINED dynamic symbols and reproves anything OUTSIDE
# glintfx:: (too much leaves the library); this gate scans UNDEFINED
# dynamic symbols and reproves anything INSIDE glintfx:: (not enough
# entered it) - neither subsumes the other.
#
# `nm` (both --shared's `-D` and --static's plain form) is the same
# POSIX/GNU-binutils tool check_exports.sh already requires, so this
# gate is if(UNIX)-guarded like port_privacy_test above, picking
# --shared or --static from the SAME BUILD_SHARED_LIBS variable that
# decides which artifact this configured tree even produces. --static
# never reproves by symbol content (declared and counted in the
# script's own output every run, GODS_LAWS.md GL-40 - a .a has no link
# step of its own, so cross-object "undefined" is the expected shape,
# not a defect); the real link-time guarantee for a static consumer is
# out of this repository's reach. Windows counterpart: tools/ci/check-
# no-undef-glintfx-win.ps1, registered as no_undef_glintfx_win_test/
# no_undef_glintfx_win_selftest in the if(WIN32) block below
# (LIB-NO-UNDEF-WIN; before that fatia this comment claimed the script
# was already wired and it was not - neither add_test nor a raw CI
# step ever called it, measured by grep against both this file and
# .github/workflows/ci.yml). See tests/parity_aliases.txt for the
# name pair. The defect is impossible there BY CONSTRUCTION (MSVC's link.exe refuses
# to produce a DLL with any unresolved internal reference, LNK2019/
# LNK1120, unlike GNU ld's default for a .so), so that script instead
# verifies the specific historical premise (both .cpp files actually
# compiled inside glintfx_library's own target, not just a test
# target) - see its own header for the full argument.
if(UNIX)
    if(BUILD_SHARED_LIBS)
        set(GLINTFX_LIB_NO_UNDEF_MODE "--shared")
    else()
        set(GLINTFX_LIB_NO_UNDEF_MODE "--static")
    endif()
    add_test(
        NAME lib_no_undef_test
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_no_undef_glintfx.py"
            "${GLINTFX_LIB_NO_UNDEF_MODE}" "$<TARGET_FILE:glintfx_library>"
    )
    set_tests_properties(lib_no_undef_test PROPERTIES LABELS consume)

    add_test(
        NAME lib_no_undef_selftest
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_no_undef_glintfx.py" --selftest
    )
    set_tests_properties(lib_no_undef_selftest PROPERTIES LABELS selftest)
endif()

# Source-parity gate (TODO.md item GATE-LIB-SOURCE-PARITY, GODS_LAWS.md
# L-36/GL-40), the DECLARED pair of lib_no_undef_test right above: that
# gate audits SYMBOLS (nothing of ours left unresolved in the shipped
# artifact); this one audits SOURCE (nothing on disk under src/
# platform/<dir>/ left OUT of that same directory's own target_sources(
# glintfx_library ...) call). Neither subsumes the other - see tests/
# tools/check_lib_source_parity.py's own header for the real defect
# that needed BOTH gaps closed to reproduce (05/09/2026, run
# 33997698610): lib_no_undef_test PASSED on the Linux side of that
# exact defect, correctly, because no caller inside glintfx_library
# meant no pending symbol to find - only comparing disk against
# target_sources() caught the missing wayland/seat_adapter.cpp and the
# never-wired src/platform/input/seat_capabilities.cpp.
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04): pure text scanner over
# versioned CMakeLists.txt files plus `git ls-files` - nothing
# platform-specific to diverge on, registered without a system guard,
# same shape as dup_laws_test/sibling_lists_test above. "nas duas
# arvores de configuracao" (TODO.md's own words for shared/static) is
# satisfied by construction, not by running twice: target_sources() is
# plain text read once from the same CMakeLists.txt both trees
# configure from (grep confirms no BUILD_SHARED_LIBS/generator-
# expression conditional inside any target_sources(glintfx_library ...)
# call in this tree today) - see that script's own header for what
# happens the day that stops being true.
add_test(
    NAME lib_source_parity_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_lib_source_parity.py" --check
        "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/tests/lib_source_exceptions.txt"
)
set_tests_properties(lib_source_parity_test PROPERTIES LABELS consume)

add_test(
    NAME lib_source_parity_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_lib_source_parity.py" --selftest
)
set_tests_properties(lib_source_parity_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Layer gate (GODS_LAWS.md GL-19, item 1: "a CI gate reproves the
# violation"). PORTED from POSIX sh (tests/tools/check_layers.sh,
# if(UNIX)-guarded, never exercised on Windows) to python3 and
# registered here WITHOUT a system guard (GATE-TREE-PARITY,
# GODS_LAWS.md GL-04, decisao do lider: "O comportamento deve ser igual
# em qualquer OS") - same shape as hygiene_coverage_test/spdx_test
# above. The old tests/tools/check_layers.sh is deleted in the same
# fatia.
add_test(
    NAME layers_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layers.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(layers_test PROPERTIES LABELS consume)

# GODS_LAWS.md GL-40 achado (revisao adversarial, 25/08/2026):
# layers_test was the ONLY test wired to this gate, and always ran
# against the real repo root (never empty) - the empty-scan floor
# inside check_layers.py was never exercised by the suite otherwise.
# Wiring --selftest here closes that gap, same consume/selftest label
# taxonomy as the other gates in this file.
# glintfx-nested-build: heavy - o --selftest do check_layers.py cria processos por controle e mediu 45,1 s no Windows estatico (14,4 a 34,2 s nos runs verdes); trinco por MEDICAO (run 37515318202, Windows estatico, onde a regua de 40 s do ctest_aggregate.py reprovou; MEASURED_HEAVY em check_ctest_parallel_policy.py), vira `PROCESSORS n` medido
add_test(
    NAME layers_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layers.py" --selftest
)
set_tests_properties(layers_selftest PROPERTIES LABELS "selftest;ferramenta_ci" RESOURCE_LOCK glintfx_nested_build)

# LAYER-DIRECTION-GATE (TODO.md; docs/plans/plano-layers-l4.md section 7 and its adendo): the direction BETWEEN layers,
# by four rules - the platform layer never includes draw2d (by name, without regard to case); draw2d includes no
# operating-system header (a closed list); core never includes gfss or gfui; gfss never includes gfui. It reuses the
# engine of check_layers.py through its policy knobs (GL-17: imported, never copied) and walks the tree with the Python
# standard library only: no compiler runs (GL-45), and the same on every system (GODS_LAWS.md GL-04), so no system guard.
add_test(
    NAME layer_direction_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layer_direction.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(layer_direction_test PROPERTIES LABELS consume)

add_test(
    NAME layer_direction_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layer_direction.py" --selftest
)
set_tests_properties(layer_direction_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# R2D-IMAGE-RESOLVER R2a (CONTRACT.md 5.3; D-W8-24, D-W8-332 and D-W8-335, with the gate shape of the R2a order):
# draw2d never includes gfss, neither directly nor through a header of core or of any other module. The gate reads the
# dependency list the COMPILER wrote during this build (the Ninja deps log, read by ONE `ninja -t deps`) for every
# object compiled from src/draw2d, and fails if any of them reached glintfx/gfss/ or src/gfss/. One process for the
# whole tree, never one compiler run per file (GODS_LAWS.md global L-11, item 6, and project GL-45). It requires the
# Ninja generator (every CI job and tools/preci.sh use it) and fails, naming the generator, under any other.
# RESOURCE_LOCK glintfx_build_dir: `ninja -t deps` opens the deps log of this build directory, and Ninja may rewrite
# that log when it opens it; the lock keeps every other writer of the build directory away meanwhile.
# The PROBE: one translation unit, generated at configure time, that includes every public header of draw2d. Some
# public headers are included by no .cpp of src/draw2d (measured on 12/10/2026: stroke.hpp and vertex_2d.hpp), so
# without it the compiler would never write their closure into the deps log. Built in `all`, never linked, never run.
file(GLOB GLINTFX_DRAW2D_PROBE_HEADERS CONFIGURE_DEPENDS LIST_DIRECTORIES false
    RELATIVE "${PROJECT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/include/glintfx/draw2d/*.hpp" "${PROJECT_SOURCE_DIR}/include/glintfx/draw2d/*.h")
set(GLINTFX_DRAW2D_PROBE_TEXT "// Generated by tests/CMakeLists.txt (R2D-IMAGE-RESOLVER R2a). Do not edit.\n")
foreach(GLINTFX_DRAW2D_PROBE_HEADER IN LISTS GLINTFX_DRAW2D_PROBE_HEADERS)
    string(APPEND GLINTFX_DRAW2D_PROBE_TEXT "#include <${GLINTFX_DRAW2D_PROBE_HEADER}>\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/draw2d_include_direction_probe.cpp"
    CONTENT "${GLINTFX_DRAW2D_PROBE_TEXT}")
add_library(draw2d_include_direction_probe OBJECT "${CMAKE_CURRENT_BINARY_DIR}/draw2d_include_direction_probe.cpp")
target_link_libraries(draw2d_include_direction_probe PRIVATE glintfx::glintfx)
glintfx_apply_compile_options(draw2d_include_direction_probe)
add_test(
    NAME draw2d_include_direction_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_draw2d_include_direction.py" --check
        --source "${PROJECT_SOURCE_DIR}"
        --build "${PROJECT_BINARY_DIR}"
        --ninja "${CMAKE_MAKE_PROGRAM}"
        --generator "${CMAKE_GENERATOR}"
        --probe "${CMAKE_CURRENT_BINARY_DIR}/draw2d_include_direction_probe.cpp"
)
set_tests_properties(draw2d_include_direction_test PROPERTIES LABELS consume RESOURCE_LOCK glintfx_build_dir)

# R2a: the selftest of check_draw2d_include_direction.py, over canned `ninja -t deps` text and a canned
# compile_commands.json in a temp dir; no compiler and no ninja run. The executor requires exit 0 and the exact line
# with the control count: dropping a control is a visible change, never a silent one.
add_test(
    NAME draw2d_include_direction_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 19 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_draw2d_include_direction.py" --selftest
)
set_tests_properties(draw2d_include_direction_selftest PROPERTIES LABELS selftest)

# ORACULO DIFERENCIAL DE CAMADAS (LAYERS-GATE-GFSS-GFUI sub-fatia L-5,
# docs/plano-layers-l5.md, GODS_LAWS.md projeto GL-45, decisao do lider
# 23/09/2026): pergunta ao COMPILADOR DE VERDADE (-H no GCC/Clang,
# /showIncludes no MSVC) o que cada fixture de check_layers.py de fato
# puxa, e reprova quando o compilador viu cabecalho proibido ser puxado e
# o portao, pra aquela MESMA fixture, deixou passar. A GL-45 e' inequivoca:
# o oraculo SO' roda no CI do servidor - registrado SEM guarda de sistema
# (mesma forma de layers_test acima), pra dar PARIDADE DE INVENTARIO nos
# dois lados do ctest -N em TODO sistema.
#
# NAO usa a propriedade DISABLED (DECISOES_AUTONOMAS.md 23/09/2026,
# achado do implementador de L-5, MEDIDO: com DISABLED, `ctest -N` grava
# o sufixo literal " (Disabled)" e tests/tools/check_test_parity.py
# QUEBRAVA no parse dessa linha - nao uma paridade vermelha comum, um
# crash do proprio parser, na primeira perna que alimentasse o trabalho
# `parity` com um teste desligado; o portao de paridade ja foi corrigido
# nesta mesma fatia pra reconhecer o sufixo, mas o mecanismo de
# desligar TROCOU pra nao depender so' disso). Em vez disso: SKIP_
# RETURN_CODE 77 (o valor convencional do CTest pra "pulado") - o teste
# fica registrado IDENTICO em todo sistema, sem sufixo nenhum em `ctest
# -N`, e o proprio `check_layers_oracle.py` decide em tempo de EXECUCAO
# se roda ou pula, recebendo a opcao `GLINTFX_LAYERS_ORACLE` como quinto
# argumento (`ON`/`OFF`, literal do CMake) - so' roda quando ela e' `ON`
# **e** `GITHUB_ACTIONS` e' "true" ao mesmo tempo (skip_if_not_enabled(),
# GODS_LAWS.md GL-45: nem ligando a opcao a mao nesta maquina). Com a
# opcao OFF (default, ou em qualquer perna/trabalho fora dos seis
# escolhidos), o `ctest` local mostra "Skipped" - visivel (GODS_LAWS.md
# GL-40), nunca um pulo calado - e NENHUM processo do oraculo nasce.
# glintfx-build-dir: reads-only - so' le compile_commands.json do build dir; escreve so' em fixtures temporarias (snapshot antes/depois: 0 alteracoes, 29/09/2026)
add_test(
    NAME layers_oracle_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layers_oracle.py"
        "${CMAKE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layers.py"
        "${CMAKE_CXX_COMPILER_FRONTEND_VARIANT}"
        "${GLINTFX_LAYERS_ORACLE}"
)
set_tests_properties(layers_oracle_test PROPERTIES LABELS consume TIMEOUT 900 SKIP_RETURN_CODE 77)

# Autoteste do oraculo - saidas ENLATADAS, ZERO compilador (docs/plano-
# layers-l5.md §10.1, controle O-0: o executor real levanta excecao se
# for chamado durante --selftest). Roda em TODO sistema, opcao ligada ou
# nao - mesma taxonomia consume/selftest dos demais portoes deste
# arquivo.
# glintfx-nested-build: heavy - zero compilador, mas o --selftest exporta as fixturas do check_layers.py (3409 diretorios e 2174 arquivos criados, 2184 arquivos e 3111 diretorios apagados, medido em container Linux em 21/10/2026): custo de sistema de arquivos, 0,90 s no Fedora, 6,4 a 32,8 s (mediana 12,8 s) nos 45 runs verdes do Windows estatico e 58,5 s no run 39546765562 (Windows estatico, regua de 40 s do ctest_aggregate.py reprovou), sempre sobreposto a public_name_collision_test (46 de 46 jobs estaticos); trinco por MEDICAO (MEASURED_HEAVY em check_ctest_parallel_policy.py), nao por build aninhado
add_test(
    NAME layers_oracle_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layers_oracle.py" --selftest
)
set_tests_properties(layers_oracle_selftest PROPERTIES LABELS "selftest;ferramenta_ci" RESOURCE_LOCK glintfx_nested_build)

# LAYERS-ORACLE-REPORT sub-fatia J1 (docs/plano-w7c-adendo-
# revalidacao.md secao 3.J, achado N8, decisao D-A11, 24/09/2026): as
# tres copias do passo "Relatorio do oraculo de camadas" em ci.yml
# extraiam o relatorio do oraculo com `grep '^check_layers_oracle.py:'`
# sobre o LastTest.log INTEIRO - o layers_oracle_selftest ACIMA imprime
# linhas com o mesmo prefixo (a mesma funcao f"{SCRIPT_NAME}: ..." roda
# nos dois caminhos), entao se layers_oracle_test parar de rodar, o
# passo que existe para acusar essa ausencia passa VERDE FALSO com o
# texto do autoteste. extract_oracle_report.py extrai por BLOCO de
# teste do proprio ctest, nunca por prefixo de linha solto - ver o
# cabecalho do script para o furo medido e reproduzido no --selftest
# dele.
add_test(
    NAME extract_oracle_report_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/extract_oracle_report.py" --selftest
)
set_tests_properties(extract_oracle_report_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# FACADE-PIN, G2 (docs/plano-conserto-fachadas-uaf.md sec. 9, GODS_
# LAWS.md GL-19/L-36): the portao G1 (the pinned_adapter<A> concept
# every port now requires) structurally cannot reach - a class that
# registers `this` with the OS but is never selected through a port at
# all (wayland_shell_adapter, wayland_seat_adapter). Unguarded, same
# GATE-TREE-PARITY reasoning layers_test above already gives: this
# scan reads text, never builds anything platform-specific.
add_test(
    NAME self_registration_pinned_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_self_registration_pinned.py"
        "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(self_registration_pinned_test PROPERTIES LABELS consume)

add_test(
    NAME self_registration_pinned_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_self_registration_pinned.py" --selftest
)
set_tests_properties(self_registration_pinned_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# C-OPT id gate (docs/plano-w6b-placa-e-laco.md fatia 2a, GODS_LAWS.md
# GL-26/GL-40): gltfx_gfx_option's own append-only numeric ids (include/
# glintfx/platform/gl/gfx_option.hpp), cross-checked against the
# registry table's own row order and "dado" name strings (src/platform/
# gl/gfx_option_registry.hpp) - see that script's own header for the
# full four-item contract. Registered unguarded, same shape as
# layers_test/layers_selftest just above (this gate is pure text
# analysis, no OS-specific behavior to diverge on).
add_test(
    NAME gfx_option_ids_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_gfx_option_ids.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(gfx_option_ids_test PROPERTIES LABELS consume)

add_test(
    NAME gfx_option_ids_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_gfx_option_ids.py" --selftest
)
set_tests_properties(gfx_option_ids_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# GL-05/GL-06 gate (GODS_LAWS.md, "Gate GL-05/GL-06" job of
# .github/workflows/ci.yml): proves the repository has no forbidden
# term (see tests/tools/check_no_x11.py's own header for the GL-40
# findings this gate exists to close). Wiring it here too, not only in
# the standalone CI job, gives a local `ctest -R x11` and folds it into
# the same consume/selftest label taxonomy as the other gates in this
# file.
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04, decisao do lider: "O
# comportamento deve ser igual em qualquer OS"): PORTED from POSIX sh
# (tests/tools/check_no_x11.sh, if(UNIX)-guarded, never exercised on
# Windows even though the check itself is plain-text scanning with no
# Unix-specific mechanism behind it) to python3 and registered here
# WITHOUT a system guard - same shape layers_test/spdx_test above. The
# old tests/tools/check_no_x11.sh is deleted in the same fatia.
add_test(
    NAME x11_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_no_x11.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(x11_test PROPERTIES LABELS consume)

add_test(
    NAME x11_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_no_x11.py" --selftest
)
# FAIL_REGULAR_EXPRESSION, the SAME belt dep_zero_trace_selftest/spdx_
# selftest wear (GODS_LAWS.md GL-40): check_no_x11.py's own aggregator
# (a plain Python `all(controls)` over each control's own boolean
# return) does not share the POSIX-sh shared-global-variable collision
# the sh sibling's own DEPZERO-SELFTEST-FIX had to close, but the belt
# costs nothing and keeps the taxonomy uniform across every selftest in
# this file, sh or python3 alike.
set_tests_properties(x11_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# GODS_LAWS.md L-17/GL-22 gate (o gemeo do gemeo, TDD para o achado do
# time-lead nesta fatia, LASTERROR-CLEAR): prova que todo Win32/WGL
# call em src/platform/win32/ cujo fracasso este projeto atribui via
# ::GetLastError() tem o thread-local LIMPO (::SetLastError(0);)
# imediatamente antes - ver tests/tools/check_win32_last_error_
# cleared.py's own header comment para o incidente-fonte (os_error_
# code=203, ERROR_ENVVAR_NOT_FOUND, relatado por um SwapBuffers() que
# nada tem a ver com variavel de ambiente, run 34171429194 "Windows -
# estatico"). Portavel de proposito (varredura de texto puro, GATE-
# TREE-PARITY - mesma forma x11_test acima), roda em qualquer SO sem
# precisar de toolchain Windows, e reprova ANTES do conserto desta
# fatia (RED provado localmente antes do commit) - a unica prova que
# a superficie inteira, nao so o sitio que o CI mediu, foi consertada.
add_test(
    NAME win32_last_error_cleared_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_win32_last_error_cleared.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(win32_last_error_cleared_test PROPERTIES LABELS consume)

add_test(
    NAME win32_last_error_cleared_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_win32_last_error_cleared.py" --selftest
)
set_tests_properties(win32_last_error_cleared_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# GL-GPU-KIND driver-name table gate (docs/plano-w6b-fatias-5b-
# revisao.md sec. 3/4.3, D-W6b-30/38, GODS_LAWS.md GL-40): proves gpu.
# hpp's own GLINTFX-DRM-DRIVER-TABLE marked line and drm_gpu_kind.cpp's
# own if-chain name the SAME set of DRM driver names. Registered
# unguarded from birth (check_drm_driver_table.py's own header - the
# GATE-TREE-PARITY lesson x11_test/x11_selftest already paid for once,
# not repeated here).
add_test(
    NAME drm_driver_table_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_drm_driver_table.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(drm_driver_table_test PROPERTIES LABELS consume)

add_test(
    NAME drm_driver_table_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_drm_driver_table.py" --selftest
)
set_tests_properties(drm_driver_table_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# System library loads (DXCORE-LOAD-SYSTEM32): every LoadLibrary* in src/ and include/ is a
# LoadLibraryExW call that asks for the system directory. A text scan, so it runs on every system.
add_test(
    NAME system_dll_load_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_system_dll_load.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(system_dll_load_test PROPERTIES LABELS consume)

add_test(
    NAME system_dll_load_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_system_dll_load.py" --selftest
)
set_tests_properties(system_dll_load_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# C-heap confinement (S5C-OPEN-NOTHING-MADE, revisao R2 A4): the malloc family is called only in
# src/core/heap_c.cpp, the seam renderer_2d_facade_refusal_test counts. The gate's own selftest is a
# fixture with a malloc in memory, which must be caught; the scan floor refuses an empty scan (GL-40).
add_test(
    NAME c_heap_confined_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_c_heap_confined.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(c_heap_confined_test PROPERTIES LABELS consume)

add_test(
    NAME c_heap_confined_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_c_heap_confined.py" --selftest
)
set_tests_properties(c_heap_confined_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# Port privacy gate (ARCH-PORTS, TDD case R5, GODS_LAWS.md GL-19/GL-40):
# proves the ARCH-PORTS gatilho de parada holds - nothing installed,
# nothing exported, adapter list closed - see check_port_privacy.sh's
# own header for the four sub-checks. The library-path argument is
# "NONE" in static mode (sub-check (d), the dynamic-symbol scan, has no
# artifact to inspect there and says so instead of skipping silently -
# GODS_LAWS.md GL-40). POSIX sh; same declared downgrade as layers_test
# above.
if(UNIX)
    if(BUILD_SHARED_LIBS)
        set(GLINTFX_PORT_PRIVACY_LIB_ARG "$<TARGET_FILE:glintfx_library>")
    else()
        set(GLINTFX_PORT_PRIVACY_LIB_ARG "NONE")
    endif()
    add_test(
        NAME port_privacy_test
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_port_privacy.sh"
            "${CMAKE_SOURCE_DIR}"
            "${GLINTFX_PORT_PRIVACY_LIB_ARG}"
    )
    set_tests_properties(port_privacy_test PROPERTIES LABELS consume)

    add_test(
        NAME port_privacy_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_port_privacy.sh" --selftest
    )
    set_tests_properties(port_privacy_selftest PROPERTIES LABELS selftest)
endif()

# Dependency-zero gate (DEPZERO-GATE, TODO.md, GODS_LAWS.md GL-07/GL-40):
# proves NOTHING in the tracked tree introduces a third-party
# dependency - three sub-checks (CMake surface, include surface, the
# built artifact's own DT_NEEDED) closed by FORM and POLARITY, never by
# a growing forbidden-name list - see check_dep_zero.py's own header
# for the full rationale, including two corrections found by measuring
# the real tree before writing this gate (own public headers consumed
# via <glintfx/...>, and the two CMake-generated headers export.hpp/
# version_macros.hpp) that the planning document's enumeration missed.
# Decision of the leader, 28/08/2026 (AskUserQuestion): this gate bites
# in BOTH commit (tools/git-hooks/pre-commit, installed by
# tools/git-hooks/install.sh) and CI - this is the CI half.
#
# DEPZERO-GATE-PY (GODS_LAWS.md GL-04, decisao do lider: "O
# comportamento deve ser igual em qualquer OS"): sub-checks (a)/(b)
# used to be POSIX sh, `if(UNIX)`-guarded, and NEVER ran on the
# `windows` CI job or in the pre-commit hook on Windows - the exact gap
# this port closes. Ported to check_dep_zero.py, registered here
# UNGUARDED, the same shape check_spdx.py/check_vendor_purity.py/
# dep_zero_trace already proved works on all five platforms.
# find_program(...NAMES python3 python REQUIRED): same resolution
# dep_zero_trace's own registration below already uses (cached, so
# this earlier call does not re-search) - see that registration's own
# comment for why NAMES python3 python and not find_package(Python3).
#
# Sub-check (c) (readelf -d, the built artifact's own DT_NEEDED) has NO
# Windows-shaped equivalent to run here: DEPZERO-PARITY-WIN
# (03/09/2026) already gave Windows its OWN, separate parity script
# (tools/ci/check-dep-zero-win.ps1, dumpbin /imports). The library-path
# argument is therefore three-valued, not two: the real .so on a shared
# Linux/BSD build, "NONE" in static mode (unchanged, GODS_LAWS.md
# GL-40's declared-skip shape), and "WINDOWS-SEPARATE" on WIN32 (a
# THIRD declared skip, honest and distinct from the static one -
# check_dep_zero.py's own check_needed_allowlist() and this port's
# selftest_needed_windows_separate_skip control, see that file's own
# header, departure 2).
find_program(GLINTFX_PYTHON3_EXECUTABLE NAMES python3 python REQUIRED)

if(WIN32)
    set(GLINTFX_DEP_ZERO_LIB_ARG "WINDOWS-SEPARATE")
elseif(BUILD_SHARED_LIBS)
    set(GLINTFX_DEP_ZERO_LIB_ARG "$<TARGET_FILE:glintfx_library>")
else()
    set(GLINTFX_DEP_ZERO_LIB_ARG "NONE")
endif()
add_test(
    NAME dep_zero_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dep_zero.py"
        "${CMAKE_SOURCE_DIR}"
        "${GLINTFX_DEP_ZERO_LIB_ARG}"
)
set_tests_properties(dep_zero_test PROPERTIES LABELS consume)

# glintfx-nested-build: heavy - o --selftest do check_dep_zero.py configura projetos CMake de fixtura (56,7 s no Windows estatico e 60,7 s no compartilhado sob --parallel, CI 36535342498, acima de 40 s); trinco PROVISORIO, vira `PROCESSORS n` medido na etapa 3 da A5
# glintfx-blob: fora - configura projetos CMake de fixtura (pesado); coberto pelo ctest do preci
add_test(
    NAME dep_zero_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dep_zero.py" --selftest
)
# DEPZERO-SELFTEST-FIX (28/08/2026, GODS_LAWS.md GL-40): belt on top of
# the exit code, same shape dep_zero_trace_selftest/spdx_selftest/
# vendor_purity_selftest below already wear - costs nothing and keeps
# the taxonomy uniform across every selftest in this file.
set_tests_properties(dep_zero_selftest PROPERTIES
    LABELS selftest
    RESOURCE_LOCK glintfx_nested_build
    FAIL_REGULAR_EXPRESSION "FAILED")
# TIMEOUT override, MEASURED not guessed (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep are
# written at embed_win_test): worst completed time 60.66 s ("Windows - compartilhado", CI
# 36535342498, the run the comment above already cites, re-read from its log; the thirteen runs
# 38177249612 to 38672501272 went up to 55.11 s); rule 4: 3 x 60.66 = 181.98 -> 210 s.
set_tests_properties(dep_zero_selftest PROPERTIES TIMEOUT 210)

# PARITY-GATE: sub-check (c) given a NAME OF ITS OWN, unconditional
# (reuses GLINTFX_DEP_ZERO_LIB_ARG computed above, so it sees the same
# real .so / "NONE" / "WINDOWS-SEPARATE" the bundled dep_zero_test
# call already does) - the achado this fatia closes: check-dep-zero-
# win.ps1's own dep_zero_binary_win_test had no Linux-side ctest name
# to pair with in tests/parity_aliases.txt, because sub-check (c) used
# to live only INSIDE dep_zero_test's bundled a+b+c verdict. On
# Windows this prints the "declared not applicable, see check-dep-
# zero-win.ps1" message and passes - the real binary check on Windows
# runs there, not here, by design (GODS_LAWS.md GL-04, mechanism
# differs, coverage does not).
add_test(
    NAME dep_zero_binary_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dep_zero.py"
        --binary-only "${GLINTFX_DEP_ZERO_LIB_ARG}"
)
set_tests_properties(dep_zero_binary_test PROPERTIES LABELS consume)

# glintfx-blob: fora - chama cmake/ferramentas de binario (pesado); coberto pelo ctest do preci

add_test(
    NAME dep_zero_binary_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dep_zero.py" --selftest-binary-only
)
set_tests_properties(dep_zero_binary_selftest PROPERTIES
    LABELS selftest
    FAIL_REGULAR_EXPRESSION "FAILED")

# Dependency-zero TRACE gate (DEPZERO-TRACE, TODO.md, GODS_LAWS.md
# GL-07/GL-12/GL-40; decision of the leader, 28/08/2026, AskUserQuestion:
# "Trocar o mecanismo: perguntar ao CMake"): the second oracle for the
# SAME law dep_zero_test above enforces, asking the CMake INTERPRETER
# what it actually executed (--trace-expand --trace-format=json-v1,
# plus the codemodel-v2 file API reply as a witness) instead of
# interpreting the TEXT of the CMakeLists.txt/*.cmake surface -
# tests/tools/check_dep_zero_trace.py's own header comment carries the
# full rationale (the nine escapes two adversarial reviews found
# against the text-based sub-check (a), why python3 is the authorized
# tool for this specific job under GODS_LAWS.md GL-07's own
# "ferramenta de build" clarification of 28/08/2026, and the six rules
# R1..R6 this file judges the trace/codemodel against). check_dep_
# zero.sh's OWN sub-checks (b) (include surface) and (c) (the built
# artifact's DT_NEEDED, immediately above) are UNTOUCHED here - only
# its sub-check (a), the one nine escapes were found against, is
# superseded, and the OLD text machinery for (a) is retired in a
# SEPARATE, later fatia (DEPZERO-SHALLOW), never in the same commit
# that adds a not-yet-proven oracle (GODS_LAWS.md house rule of
# 28/08/2026: "portao que nunca reprovou nao e portao").
#
# Registered on ALL FIVE platforms, WITHOUT an if(UNIX) guard, same as
# dep_zero_test/dep_zero_selftest above since DEPZERO-GATE-PY: the
# mechanism is CMake's own trace and file API, identical on Windows
# (the same reply real IDEs consume there daily - cmake-file-api(7))
# and on the four POSIX targets - there is no POSIX-sh dependency to
# downgrade away from here.
#
# find_program(..., NAMES python3 python REQUIRED): resolves the
# interpreter by searching PATH for either name (python3 on the four
# POSIX targets, python on windows-latest, whose default Python 3.12
# install does not necessarily expose a "python3" alias - measured via
# actions/runner-images' own Windows2025-Readme.md, 29/08/2026), the
# SAME built-in mechanism find_program() already provides for
# clang-format/clang-tidy/cppcheck a little further down in this file.
# Deliberately NOT find_package(Python3 COMPONENTS Interpreter): that
# call is itself a find_package() invocation, and check_dep_zero.py
# (the text-based gate above, registered via this exact cached
# GLINTFX_PYTHON3_EXECUTABLE) pattern-matches every find_package()
# call against ITS OWN allowlist. Caught live (29/08/2026, tools/
# preci.sh --fast, stage_ctest, back when this gate was still the
# POSIX sh check_dep_zero.sh): dep_zero_test reproved THIS FILE's own
# find_package(Python3 ...REQUIRED) line the moment it first ran,
# citing tests/CMakeLists.txt by name - correct behavior on that
# gate's part, but fixing it would mean editing the allowlist, which
# is explicitly out of scope here (DEPZERO-SHALLOW, not DEPZERO-TRACE).
# find_program() is a DIFFERENT CMake command that check_dep_zero.py
# never inspects (it matches only "find_package("), so this line
# satisfies both oracles without widening either fatia's declared
# scope. Cached: this call reuses the SAME result the dep_zero_test
# registration above already resolved, no re-search.
find_program(GLINTFX_PYTHON3_EXECUTABLE NAMES python3 python REQUIRED)

# RUN_SERIAL TRUE: the script RE-CONFIGURES this exact build directory
# (to obtain the trace and file API reply) - running it concurrently
# with another ctest case would race the generator over the same
# build files, the identical reasoning embed_dll_colocation_test
# documents for its own nested configure, applied here to a configure
# of THIS project's own build dir instead of a fixture's.
add_test(
    NAME dep_zero_trace
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dep_zero_trace.py"
        "${PROJECT_SOURCE_DIR}"
        "${PROJECT_BINARY_DIR}"
)
# glintfx-build-dir: escreve - reconfigura o build dir inteiro (MEDIDO 29/09/2026: 56 arquivos alterados). Mantem RUN_SERIAL (os leitores acima
# leem compile_commands.json e CTestTestfile.cmake, que ele reescreve) e ganha o mesmo trinco dos outros escritores.
set_tests_properties(dep_zero_trace PROPERTIES LABELS consume RUN_SERIAL TRUE RESOURCE_LOCK glintfx_build_dir)

# --selftest here runs entirely against DISPOSABLE fixtures under
# mktemp (tests/tools/check_dep_zero_trace.py's own selftest_main(),
# each fixture is a tiny throwaway CMake project configured fresh) -
# it does not touch this build directory at all, so it needs neither
# RUN_SERIAL nor the source/build-dir arguments dep_zero_trace above
# takes. FAIL_REGULAR_EXPRESSION, the SAME belt dep_zero_selftest above
# already wears (GODS_LAWS.md GL-40): this script's own aggregator
# (selftest_main(), a plain Python list comprehension over each
# control's boolean return - no POSIX-sh shared-global-variable
# collision is even POSSIBLE here, unlike the bug DEPZERO-SELFTEST-FIX
# fixed in the sibling sh gates) does not share that specific failure
# mode, but the belt costs nothing and keeps the taxonomy uniform
# across every selftest in this file, sh or python3 alike.
# glintfx-blob: fora - configura projetos CMake de fixtura (pesado); coberto pelo ctest do preci
# glintfx-nested-build: heavy - o --selftest configura projetos CMake de fixtura e mediu 51,0 s no Windows estatico (16,7 a 34,7 s nos runs verdes); trinco por MEDICAO (run 37515318202, Windows estatico, onde a regua de 40 s do ctest_aggregate.py reprovou; MEASURED_HEAVY em check_ctest_parallel_policy.py), vira `PROCESSORS n` medido
add_test(
    NAME dep_zero_trace_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dep_zero_trace.py"
        --selftest
)
set_tests_properties(dep_zero_trace_selftest PROPERTIES
    LABELS selftest
    RESOURCE_LOCK glintfx_nested_build
    FAIL_REGULAR_EXPRESSION "FAILED")

# Duplicated-law gate (GODS_LAWS.md / ESCOPO.md separacao LEI/ESCOPO,
# 26/08/2026 - proposta em
# /var/tmp/glintfx-plan/separacao-leis-escopo.md secao 5, executada na
# fase 2): proves the DUP-BLOCK anchored text in GODS_LAWS.md and
# ESCOPO.md stays byte-for-byte identical (see
# tests/tools/check_dup_laws.py's own header for the two motives of
# duplication - decisao do lider vs. duvida do orquestrador).
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04, decisao do lider: "O
# comportamento deve ser igual em qualquer OS"): PORTED from POSIX sh
# (tests/tools/check_dup_laws.sh, if(UNIX)-guarded, never exercised on
# Windows even though the check itself is plain-text comparison with no
# Unix-specific mechanism behind it) to python3 and registered here
# WITHOUT a system guard - same shape layers_test/x11_test above. The
# old tests/tools/check_dup_laws.sh is deleted in the same fatia.
add_test(
    NAME dup_laws_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dup_laws.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(dup_laws_test PROPERTIES LABELS consume)

add_test(
    NAME dup_laws_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dup_laws.py" --selftest
)
set_tests_properties(dup_laws_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Sibling-list gate (TODO.md item GATE-SIBLING-LIST, GODS_LAWS.md
# L-36/GL-40, 09/09/2026): generalizes dup_laws_test's own anchor-pair
# idea (right above) from a hardcoded two-file byte-for-byte compare to
# any number of pairs, discovered by GROUP NAME across the whole
# tracked tree, compared by TOKEN-SET equality - required because this
# project's own real pair (tests/tools/check_port_privacy.sh's
# KNOWN_ADAPTER_CLASSES/KNOWN_PORT_NAMES and tools/ci/check-port-
# privacy-win.ps1's own copy) is written once in POSIX sh and once in
# PowerShell, never byte-identical even when the closed set of names is
# exactly the same. See tests/tools/check_sibling_lists.py's own header
# for the six-times-warned-in-prose defect this closes, and for why it
# is opt-in by explicit `# GLINTFX-SIBLING-LIST:<id>:START/END` marker,
# never by textual similarity between two lists that merely look alike
# (check_dep_zero.py's own system-library allowlist and check-dep-
# zero-win.ps1's own IMPORT_ALLOWLIST_EXACT are exactly such a pair,
# and legitimately never equal - left unmarked on purpose).
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04): pure text scanner over
# versioned files (git ls-files), nothing platform-specific to
# diverge on - registered without a system guard, same shape as
# dup_laws_test right above.
add_test(
    NAME sibling_lists_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_sibling_lists.py" --check "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(sibling_lists_test PROPERTIES LABELS consume)

add_test(
    NAME sibling_lists_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_sibling_lists.py" --selftest
)
set_tests_properties(sibling_lists_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Cobertura de pacote de sistema (achado do lider, GHA run 34056358894,
# commit 40c2622, 06/09/2026: catorze jobs Linux vermelhos porque
# nenhum dos cinco alvos instalava o pacote que fornece egl.pc depois
# que cmake/GlintfxEgl.cmake passou a exigi-lo via pkg_check_modules -
# GODS_LAWS.md L-44, "portao que nunca rodou no ambiente real nao e
# portao"). Deriva os dois lados ao vivo (modulos REQUIRED de
# cmake/*.cmake, jobs que configuram a arvore principal em
# .github/workflows/ci.yml) e cruza contra uma tabela modulo->pacote
# por familia de distro MEDIDA (ver o cabecalho de
# check_pkg_dep_coverage.py para a fonte de cada linha) - nunca
# hardcoded contra a lista de pacotes de hoje.
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04): scanner de texto puro sobre
# arquivos versionados, sem executar nada especifico de plataforma -
# registrado sem guarda de sistema, mesma forma de x11_test/
# dup_laws_test acima.
add_test(
    NAME pkg_dep_coverage_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_pkg_dep_coverage.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(pkg_dep_coverage_test PROPERTIES LABELS consume)

add_test(
    NAME pkg_dep_coverage_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_pkg_dep_coverage.py" --selftest
)
set_tests_properties(pkg_dep_coverage_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# [[nodiscard]] gate (CE-4 of CORE-ERROR, TODO.md; RSLT-PARITY-WIN,
# GODS_LAWS.md GL-04, ordem do lider 03/09/2026): proves
# glintfx::gltfx_rslt<T>'s [[nodiscard]] is a real compiler diagnostic
# by compiling a fixture that drops the result (must FAIL) and one that
# uses it (must succeed) - see check_nodiscard_rslt.py's own header.
# Two include dirs, not one (same pair glintfx_set_target_include_dirs()
# gives every real target at BUILD_INTERFACE, cmake/GlintfxLibrary.cmake):
# err.hpp pulls in the GENERATED glintfx/export.hpp for GLINTFX_API, which
# only exists under GLINTFX_GENERATED_INCLUDE_DIR, not under the
# committed include/ tree. Compile-only (-c / /c in the script, no
# link), so no glintfx build artifact is needed here at all - the same
# reason PROJECT_SOURCE_DIR/include is passed directly rather than an
# installed prefix. Python (GLINTFX_PYTHON3_EXECUTABLE, already
# resolved above for dep_zero_trace), registered on ALL FIVE
# PLATFORMS, WITHOUT an if(UNIX) guard, unlike the POSIX-sh predecessor
# this replaces: check_nodiscard_rslt.py's own header carries the full
# reasoning (same "Windows has no sh by default" problem dep_zero_
# trace's own header already solved for a different gate, by trading
# the same mechanism away). CMAKE_CXX_COMPILER_ID selects MSVC's own
# diagnostic (C4834) vs. GCC/Clang's (nodiscard/discard/unused) inside
# the script - never guessed from the compiler path.
#
# STD-FLAG-WIN (estreia real no Windows, run 33832169390, GODS_LAWS.md
# L-44/L-49): the script used to hardcode the literal "/std:c++23" for
# MSVC. That literal is NOT a flag any MSVC version has ever accepted -
# CMAKE_CXX23_STANDARD_COMPILE_OPTION (Compiler/MSVC-CXX.cmake, this
# machine's CMake 4.1.6) resolves C++23 to "-std:c++latest" instead, on
# every MSVC new enough to support C++23 at all. The estreia's own log
# proved this live: `cl : Command line warning D9002 : ignoring unknown
# option '/std:c++23'`, cl.exe fell back to its pre-C++17 default, and
# <string_view>/<variant> then failed with C2039 "is not a member of
# 'std'" - the C2238 the coordinator first saw was a CASCADE off that,
# not a GLINTFX_API/export-header problem (that hypothesis is REFUTED:
# the real "Build" step of the SAME job, using the SAME cl.exe, already
# compiles this exact header successfully by going through CMake's own
# CXX_STANDARD 23 property, cmake/GlintfxCompileOptions.cmake, which
# resolves to whatever CMAKE_CXX23_STANDARD_COMPILE_OPTION says for
# THIS specific detected compiler/version - never a literal string this
# file or the python script gets to invent on its own). Passing that
# CMake-resolved variable through as a new argument, instead of letting
# either script hardcode a per-compiler literal a second time, is the
# fix: whatever flag spelling let the real target build is the exact
# same flag spelling the standalone fixture compile now uses, on every
# platform, not just MSVC - GCC/Clang already accepted the old literal
# only because "-std=c++23" happens to be their real flag too, not
# because hardcoding was ever the right design.
add_test(
    NAME nodiscard_rslt_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_nodiscard_rslt.py"
        "${PROJECT_SOURCE_DIR}/include"
        "${GLINTFX_GENERATED_INCLUDE_DIR}"
        "${CMAKE_CXX_COMPILER}"
        "${CMAKE_CXX_COMPILER_ID}"
        "${CMAKE_CXX23_STANDARD_COMPILE_OPTION}"
)
set_tests_properties(nodiscard_rslt_test PROPERTIES LABELS consume)

# NODISCARD-FIXTURA1-TAUTOLOGICA (TODO.md): the verdict on the envelope
# fixture's compiler output has its own selftest, fed with real GCC and
# Clang output captured as text. No compiler is run here (GODS_LAWS.md GL-45).
add_test(
    NAME nodiscard_rslt_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_nodiscard_rslt.py" --selftest
)
set_tests_properties(nodiscard_rslt_selftest PROPERTIES LABELS selftest)

# Debug-only precondition guard (correction of 25/08/2026, GODS_LAWS.md
# CORE-ERROR; RSLT-PARITY-WIN, GODS_LAWS.md GL-04, ordem do lider
# 03/09/2026): proves BOTH halves of gltfx_rslt<T>::value()/error()'s
# assert()-based precondition check - stops deterministically with a
# message in a Debug-flags compile (NDEBUG undefined), costs nothing
# and changes nothing in a Release-flags compile (NDEBUG defined) - see
# check_rslt_precondition.py's own header for the two independent UB
# shapes (primary template vs. the T=void specialization) this proves
# separately, live, rather than assumed identical, AND for the
# Windows-specific interactive-dialog risk it declares rather than
# hides. Needs the ALREADY-BUILT library's directory (unlike
# nodiscard_rslt_test above, this fixture links and RUNS, it does not
# stop at -c/-Fo) - $<TARGET_FILE_DIR:glintfx_library> (the RUNTIME
# artifact: the .so a POSIX consumer both links and loads at runtime,
# or the .dll a Windows consumer loads at runtime) and
# $<TARGET_LINKER_FILE_DIR:glintfx_library> (the LINK-time artifact:
# the SAME .so on POSIX, but glintfx.lib - the import library, a
# DIFFERENT file - on Windows) are passed SEPARATELY so the script
# never has to assume they share a directory on every platform; a
# static-mode -Wl,-rpath entry with nothing to resolve there is
# harmless, not an error. Python, registered on ALL FIVE PLATFORMS,
# WITHOUT an if(UNIX) guard - same replacement, same reasoning as
# nodiscard_rslt_test above.
# STD-FLAG-WIN (same estreia, same fix as nodiscard_rslt_test's own
# comment above - read it first): this fixture also hardcoded the
# non-existent MSVC literal "/std:c++23" and failed the SAME way,
# never reaching its own compile-and-run subject at all (the estreia's
# log: "debug fixture failed to compile", the identical D9002/C2039
# cascade). CMAKE_CXX23_STANDARD_COMPILE_OPTION replaces it here too.
#
# CRT-LINK-WIN (Windows static-mode estreia, coordinator report
# 04/09/2026, GODS_LAWS.md GL-04): once STD-FLAG-WIN above let this
# fixture actually reach LINK, the static BUILD_SHARED_LIBS mode failed
# there instead (LNK2038, RuntimeLibrary mismatch) - glintfx.lib links
# straight into the fixture's own binary in that mode, and MSVC's
# linker refuses two objects built against different C runtimes.
# $<TARGET_PROPERTY:glintfx_library,MSVC_RUNTIME_LIBRARY> is the SAME
# property CMake itself used to pick /MD or /MT when it built
# glintfx_library (policy CMP0091, unset here so CMake's own default
# applies) - passing it through, instead of the script guessing a
# literal, is what check_rslt_precondition.py's own CRT-LINK-WIN header
# comment explains in full (including why NDEBUG on/off must NOT also
# flip this).
#
# CRT-LINK-WIN-GENEX (second estreia of the SAME fatia, coordinator
# report 04/09/2026, GODS_LAWS.md GL-04): the bare $<TARGET_PROPERTY:...>
# above still failed, one step further than CRT-LINK-WIN's own fix -
# check_rslt_precondition.py rejected the value it received with
# "unrecognized MSVC_RUNTIME_LIBRARY value:
# 'MultiThreaded$<$<CONFIG:Debug>:Debug>DLL'". That literal IS the
# policy default this same comment quotes two paragraphs up - the
# property's STORED value is itself generator-expression TEXT
# ($<$<CONFIG:Debug>:Debug>, meant to be resolved against whichever
# config actually builds), and $<TARGET_PROPERTY:...> only substitutes
# that stored text verbatim; CMake does not re-scan a generator
# expression's own OUTPUT for further $<...> to evaluate; that would be
# a second, independent evaluation pass this project never asked for.
# $<TARGET_GENEX_EVAL:tgt,expr> is CMake's own construct for exactly
# this - "evaluated as a generator expression in the context of tgt
# target... enables consumption of custom target properties that
# themselves contain generator expressions" (cmake-generator-
# expressions(7), $<TARGET_GENEX_EVAL:tgt,expr>; its own doc example is
# this identical shape, $<TARGET_GENEX_EVAL:foo,$<TARGET_PROPERTY:foo,
# CUSTOM_KEYS>>) - nesting TARGET_PROPERTY inside TARGET_GENEX_EVAL adds
# the one recursive evaluation pass CMake does not do on its own,
# resolving $<CONFIG:Debug> against the SAME config this build actually
# uses and leaving one of the four canonical strings
# check_rslt_precondition.py's own MSVC_RUNTIME_LIBRARY_TO_FLAG lookup
# already expected - the script's rejection of the earlier literal was
# the piso doing its job, not a bug in the script; it is untouched by
# this fix.
add_test(
    NAME rslt_precondition_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_rslt_precondition.py"
        "${PROJECT_SOURCE_DIR}/include"
        "${GLINTFX_GENERATED_INCLUDE_DIR}"
        "$<TARGET_FILE_DIR:glintfx_library>"
        "$<TARGET_LINKER_FILE_DIR:glintfx_library>"
        "${CMAKE_CXX_COMPILER}"
        "${CMAKE_CXX_COMPILER_ID}"
        "${CMAKE_CXX23_STANDARD_COMPILE_OPTION}"
        "$<TARGET_GENEX_EVAL:glintfx_library,$<TARGET_PROPERTY:glintfx_library,MSVC_RUNTIME_LIBRARY>>"
)
set_tests_properties(rslt_precondition_test PROPERTIES LABELS consume)

# rslt_precondition_selftest - the controls of check_rslt_precondition.py
# (--selftest). They read the err.hpp phrases and compile nothing, so this
# is plain text and runs on every platform, with no guard. It is registered
# because the orphan gate (check_selftest_orphan.py) requires every
# self-declared --selftest to be cited by an add_test() here.
add_test(
    NAME rslt_precondition_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_rslt_precondition.py" --selftest
)
set_tests_properties(rslt_precondition_selftest PROPERTIES LABELS selftest)

# loop_mark_precondition_test - LOOP-CONTEXT-MARK (S1d, docs/plano-
# loop-callbacks.md sec. 3.4 item 4): the SAME subprocess-based
# molde as rslt_precondition_test right above (see check_loop_mark_
# precondition.py's own header for what differs and why), proving
# camada 4's own debug-only liveness guard actually FIRES against a
# genuinely dead object in Debug, and costs nothing in Release. Same
# eight positional arguments, same reason each one exists (that
# script's own predecessor comment three paragraphs up explains the
# MSVC runtime/CRT-linkage argument in full; unchanged here).
add_test(
    NAME loop_mark_precondition_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_loop_mark_precondition.py"
        "${PROJECT_SOURCE_DIR}/include"
        "${GLINTFX_GENERATED_INCLUDE_DIR}"
        "$<TARGET_FILE_DIR:glintfx_library>"
        "$<TARGET_LINKER_FILE_DIR:glintfx_library>"
        "${CMAKE_CXX_COMPILER}"
        "${CMAKE_CXX_COMPILER_ID}"
        "${CMAKE_CXX23_STANDARD_COMPILE_OPTION}"
        "$<TARGET_GENEX_EVAL:glintfx_library,$<TARGET_PROPERTY:glintfx_library,MSVC_RUNTIME_LIBRARY>>"
)
set_tests_properties(loop_mark_precondition_test PROPERTIES LABELS consume)

# rng_precondition_test - RNG-DIST (TODO.md W9-D, GL-40): the debug-only preconditions of the
# distributions of core/rng.hpp (zero bound; probability outside [0, 1] or NaN), proved in a real
# subprocess in both halves, on the mechanics of tools/precondition_probe.py. Same eight arguments
# as the two gates above. No if(UNIX) guard.
add_test(
    NAME rng_precondition_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_rng_precondition.py"
        "${PROJECT_SOURCE_DIR}/include"
        "${GLINTFX_GENERATED_INCLUDE_DIR}"
        "$<TARGET_FILE_DIR:glintfx_library>"
        "$<TARGET_LINKER_FILE_DIR:glintfx_library>"
        "${CMAKE_CXX_COMPILER}"
        "${CMAKE_CXX_COMPILER_ID}"
        "${CMAKE_CXX23_STANDARD_COMPILE_OPTION}"
        "$<TARGET_GENEX_EVAL:glintfx_library,$<TARGET_PROPERTY:glintfx_library,MSVC_RUNTIME_LIBRARY>>"
)
set_tests_properties(rng_precondition_test PROPERTIES LABELS consume)

# rng_precondition_selftest - the three controls of check_rng_precondition.py (--selftest):
# positive, negative and empty sweep. It compiles nothing, so it runs on every platform.
add_test(
    NAME rng_precondition_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_rng_precondition.py" --selftest
)
set_tests_properties(rng_precondition_selftest PROPERTIES LABELS selftest)

# Consumption gate (FIX-CONSUMO, achados A2/A3/A4/A6): proves the
# INSTALLED package, not the in-tree build. Installs whatever this
# build's BUILD_SHARED_LIBS mode already produced into a scratch prefix,
# then configures/builds/runs the standalone tests/package/ consumer
# against it via find_package(glintfx). POSIX sh; same declared downgrade
# as layers_test above (Windows coverage is a dedicated CI step, not a
# ctest case, because it does not have `sh` by default).
if(UNIX)
    # glintfx-build-dir: escreve (RESOURCE_LOCK glintfx_build_dir) - MEDIDO 29/09/2026: `cmake --install` escreve install_manifest.txt e GlintfxPkgConfigValidateScratch/glintfx.pc no build dir
    add_test(
        NAME consume_test
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_consume.sh"
            "${PROJECT_BINARY_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/package"
            "${CMAKE_CXX_COMPILER}"
    )
    set_tests_properties(consume_test PROPERTIES LABELS "consume;compila_biblioteca" RESOURCE_LOCK glintfx_build_dir)
endif()

# Embedding gate (FIX-CONSUMO, achado A7; FIX-CONSUMO-2, achado QA-2):
# proves glintfx works consumed via add_subdirectory (the shape
# FetchContent takes after populating the tree), not just via the
# installed package above, and that the GLINTFX_INSTALL=ON opt-in path
# genuinely installs glintfx's headers and CMake package when an
# embedding consumer asks for it. The opt-in build also declares a
# consumer target named `glintfx`, which must not hit CMake Error ...
# policy CMP0002 against glintfx's own internal target (FIX-CONSUMO-2,
# achado QA-3; see src/CMakeLists.txt). POSIX sh; same declared downgrade as
# layers_test/consume_test above: runs in the Linux jobs of the matrix,
# not on Windows, which does not have `sh` by default. Windows coverage
# of this same embedding path is a dedicated CI step, not a ctest case,
# same shape as consume_test's own Windows counterpart above -
# tools/ci/check-embed.ps1 proves the identical six things (configure/
# build/run via add_subdirectory, generated headers scoped under the
# embedded build dir, GLINTFX_INSTALL default not leaking headers, the
# GLINTFX_INSTALL=ON opt-in genuinely installing them,
# GLINTFX_BUILD_EXAMPLES=OFF in the embedded cache, and a consumer
# target named `glintfx` not colliding), invoked from
# the `windows` job in .github/workflows/ci.yml (CI-CONSUME).
if(UNIX)
    # glintfx-nested-build: heavy - monta um CMake + Ninja inteiro num diretorio temporario (35 a 115 s serial, medido pelo CTO no run 36202987723); trinco PROVISORIO, vira `PROCESSORS n` medido na etapa 3 da A5
    add_test(
        NAME embed_test
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_embed.sh"
            "${PROJECT_SOURCE_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/embed"
            "${CMAKE_CXX_COMPILER}"
    )
    set_tests_properties(embed_test PROPERTIES LABELS "consume;compila_biblioteca;montagem_propria" RESOURCE_LOCK glintfx_nested_build)
    # TIMEOUT override, MEASURED not guessed (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep
    # are written at embed_win_test): ***Timeout 120.90 sec on "Arch - estatico" (run 38247951304,
    # a killed process, not used as a time); worst completed time 93.84 s ("Arch - compartilhado",
    # run 38665857294); rule 4: 3 x 93.84 = 281.52 -> 300 s.
    set_tests_properties(embed_test PROPERTIES TIMEOUT 300)
endif()

# EMBED-DLL decision-logic gate: proves glintfx_colocate_embedded_
# runtime_dll() and glintfx_embedded_runtime_colocate_default()
# (cmake/GlintfxLibrary.cmake / cmake/GlintfxOptions.cmake) against
# every branch that matters - the escape valve, and all eight
# PROJECT_IS_TOP_LEVEL x WIN32 x BUILD_SHARED_LIBS combinations - see
# tests/embed_dll_colocation/CMakeLists.txt's own header for the full
# reasoning. Registered WITHOUT if(UNIX), on purpose, unlike every
# other consumption gate in this file: this one has zero shell/POSIX
# dependency at all (LANGUAGES NONE in the fixture means the whole
# assertion is a plain `cmake -S/-B` configure), so it is genuinely
# cross-platform and runs on the Windows job too, catching a regression
# to the decision logic before the far more expensive full MSVC
# configure/build/link/run cycle (check-embed.ps1's Invoke-RunEmbed)
# even starts. A fixed, deterministic build directory under this
# project's own binary tree, not a scratch mktemp -d: there is nothing
# to build or run here (LANGUAGES NONE), so a stale artifact from a
# previous run cannot mask this run's RESULT the way it could for a
# compiled fixture.
#
# --fresh (EMBED-DLL, achado local, tools/preci.sh --selftest): the
# claim that used to sit on this line - "re-configuring an existing
# directory is idempotent" - was WRONG, caught by actually running
# preci.sh, not by inspection. CMake refuses to reconfigure an EXISTING
# build directory whose cache already recorded a DIFFERENT generator
# ("CMake Error: generator : Ninja / Does not match the generator used
# previously: Unix Makefiles"): a stale build-preci/tests/
# embed_dll_colocation_check/ from before -G "${CMAKE_GENERATOR}"
# existed on this line had defaulted, silently, to Unix Makefiles (this
# machine has `make`, unlike the Arch CI job) - reproduced live, not
# guessed, by inspecting that stale CMakeCache.txt's own
# CMAKE_GENERATOR entry and its mtime, hours older than the fix.
# --fresh (CMake >= 3.24; this project requires >= 3.28) wipes and
# reconfigures every single ctest run of this test, closing the whole
# CLASS of "fixed path + stale cached setting" bug this same slice
# already hit for the generator - not just this one instance of it.
#
# -G "${CMAKE_GENERATOR}" (EMBED-DLL, achado do CI real, Arch nos dois
# modos): a configuracao aninhada e um PROCESSO INDEPENDENTE que NAO
# herda nada do build pai - nem gerador, nem compilador, nem caminho,
# nem variavel de cache; o que ela precisa, ela precisa receber
# explicitamente (a mesma causa ja mordeu esta fatia duas vezes antes -
# CI-CONSUME, caminho relativo virando recursao; CI-CONSUME-2, o
# compilador nao herdado no Ubuntu). Sem -G, o cmake aninhado cai no
# padrao "Unix Makefiles", que so existe onde `make` esta instalado -
# a imagem do Arch (matrix.instalar em .github/workflows/ci.yml) so
# instala `ninja`, nunca `make`, e por isso reprovou so la, nos dois
# modos (compartilhado e estatico), enquanto as outras quatro
# distribuicoes tem os dois presentes e mascaravam o defeito.
# Reproduzido ao vivo, container archlinux:latest com o MESMO comando
# de instalacao do job real ("pacman -Syu --noconfirm gcc cmake ninja
# pkgconf git wayland wayland-protocols", sem make): "CMake was unable
# to find a build program corresponding to 'Unix Makefiles'" - texto
# identico ao log do CI. Corrigido, mesmo container, verde.
#
# Varredura completa do que mais este fixture aninhado assume do
# ambiente e nao recebe explicitamente (GODS_LAWS.md GL-40 item 5 -
# enumeracao fechada por construcao, nao busca dirigida - todo
# `${...}` e todo include()/find_program()/find_package() em
# tests/embed_dll_colocation/CMakeLists.txt E nos dois arquivos reais
# que ele inclui, GlintfxOptions.cmake/GlintfxLibrary.cmake,
# conferidos um a um):
#   - Compilador: NAO se aplica. O fixture usa LANGUAGES NONE (nenhuma
#     linguagem habilitada, nenhum compilador procurado) - por isso o
#     Ubuntu nunca mordeu aqui, so em embed_test (achado anterior desta
#     mesma fatia, que E compilado).
#   - CMAKE_MODULE_PATH: o unico include() de nome nu nos dois arquivos
#     reais e `include(GenerateExportHeader)`, em GlintfxLibrary.cmake
#     linha 9 - TOPO DE ARQUIVO, fora de qualquer function(), logo ele
#     RODA SEMPRE que o fixture inclui aquele arquivo.
#     CORRECAO (revisao adversarial de 25/08/2026): a versao anterior
#     deste comentario dizia "dentro de uma funcao que este fixture
#     NUNCA chama". Era FALSO - conferido com awk, nao ha function()
#     antes da linha 9. A conclusao de que nao ha buraco SOBREVIVE, mas
#     por outro motivo: GenerateExportHeader e modulo NATIVO do CMake,
#     resolvido via CMAKE_ROOT embutido no proprio binario, nunca via
#     CMAKE_MODULE_PATH herdado do processo pai. Conclusao certa,
#     justificativa errada - e justificativa errada envelhece pior que
#     ausencia de justificativa, porque o proximo leitor a reusa.
#     Os dois include() que o fixture realmente executa usam caminho
#     absoluto completo (${GLINTFX_SOURCE_DIR}/cmake/...), nao nome nu.
#   - Toolchain/plataforma cruzada, CMAKE_BUILD_TYPE: NAO se aplicam -
#     LANGUAGES NONE nao compila nada, entao nenhum dos dois jamais e
#     lido em caminho nenhum deste fixture.
#   - Variavel de cache do pai: PROJECT_IS_TOP_LEVEL, WIN32,
#     BUILD_SHARED_LIBS, CMAKE_RUNTIME_OUTPUT_DIRECTORY e
#     CMAKE_BINARY_DIR sao TODAS definidas explicitamente pelo proprio
#     fixture, por caso, dentro do loop das 8 combinacoes e das 3
#     funcoes - nenhuma delas herdada implicitamente do pai.
#   - PATH: o `cmake` do processo aninhado ja vem de "${CMAKE_COMMAND}"
#     (caminho absoluto resolvido pelo pai), nao de um `cmake` nu que
#     dependeria do PATH do ambiente onde o teste roda.
# glintfx-build-dir: private-subdir - tests/embed_dll_colocation_check/ (MEDIDO 29/09/2026 pelo CTO: configura um build aninhado so' ali, 9 arquivos)
add_test(
    NAME embed_dll_colocation_test
    COMMAND "${CMAKE_COMMAND}"
        --fresh
        -S "${CMAKE_CURRENT_SOURCE_DIR}/embed_dll_colocation"
        -B "${CMAKE_CURRENT_BINARY_DIR}/embed_dll_colocation_check"
        -G "${CMAKE_GENERATOR}"
        "-DGLINTFX_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
)
set_tests_properties(embed_dll_colocation_test PROPERTIES LABELS consume)

# EXAMPLES-DEFAULT: the default of GLINTFX_BUILD_EXAMPLES, both branches
# (see tests/examples_option_default/CMakeLists.txt for what it proves
# and for what it leaves to embed_test). It lives HERE and not in an
# included file (D-W8-91, revokes D-W8-89): this file is the ONLY test
# registry, and tests/tools/check_single_test_registry.py fails any other
# file that registers a test.
# glintfx-build-dir: private-subdir - tests/examples_option_default_check/ (configura um build aninhado so' ali, LANGUAGES NONE, sem compilador)
add_test(
    NAME examples_option_default_test
    COMMAND "${CMAKE_COMMAND}"
        --fresh
        -S "${CMAKE_CURRENT_SOURCE_DIR}/examples_option_default"
        -B "${CMAKE_CURRENT_BINARY_DIR}/examples_option_default_check"
        -G "${CMAKE_GENERATOR}"
        "-DGLINTFX_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
)
set_tests_properties(examples_option_default_test PROPERTIES LABELS consume)

# EXAMPLES-PASS (D-W8-93, D-W8-101): the examples pass on sixteen plantas, one fresh
# configure each, WITHOUT the library (see tests/examples_pass/CMakeLists.txt
# for what it configures, and tests/tools/check_examples_pass.py for the
# expectation of each planta). The rc of each configure is the signal, read
# by the driver; no PASS_REGULAR_EXPRESSION here, on purpose.
# glintfx-build-dir: private-subdir - tests/examples_pass_check/ (um configure aninhado por planta, LANGUAGES CXX, sem construir nada)
# glintfx-nested-build: heavy - um configure aninhado por planta, dezesseis plantas, e mediu 40,90 s no Windows estatico (mediana 5,11 s em 179 amostras de 13 runs); trinco por MEDICAO (run 38672501272, Windows estatico, onde a regua de 40 s do ctest_aggregate.py reprovou; MEASURED_HEAVY em check_ctest_parallel_policy.py, EMBED-WIN-TIMEOUT D-W8-529), vira `PROCESSORS n` medido
add_test(
    NAME examples_pass_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_examples_pass.py"
        --cmake "${CMAKE_COMMAND}"
        --generator "${CMAKE_GENERATOR}"
        --source "${PROJECT_SOURCE_DIR}"
        --work "${CMAKE_CURRENT_BINARY_DIR}/examples_pass_check"
)
set_tests_properties(examples_pass_test PROPERTIES LABELS consume RESOURCE_LOCK glintfx_nested_build)
# TIMEOUT override, MEASURED not guessed (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep are
# written at embed_win_test): worst completed time 40.90 s (above); rule 4: 3 x 40.90 = 122.70 -> 150 s.
set_tests_properties(examples_pass_test PROPERTIES TIMEOUT 150)

# DEMO-1 D7 (D-W8-76, D-W8-194): every example builds as a CONSUMER of the INSTALLED glintfx. Installs this build
# into a private prefix, configures examples/ on its own (the find_package branch of examples/CMakeLists.txt) with
# CMAKE_PREFIX_PATH only there and the same compiler, builds it, and never runs it. LABELS consume: a plain consumer
# against a sanitized library fails by construction (the same reason as consume_test).
# glintfx-build-dir: escreve (RESOURCE_LOCK glintfx_build_dir) - MEDIDO 11/10/2026: `cmake --install` escreve install_manifest.txt no build dir (o unico arquivo novo no topo do build dir, medido com find -newer), gemeo do consume_test
# glintfx-nested-build: heavy - instala a biblioteca num prefixo proprio (cmake --install) e configura e constroi examples/ contra ela com o gerador desta construcao, CMAKE_GENERATOR (build aninhado)
add_test(
    NAME examples_consume_installed_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_examples_consume.py"
        --cmake "${CMAKE_COMMAND}"
        --generator "${CMAKE_GENERATOR}"
        --compiler "${CMAKE_CXX_COMPILER}"
        --build "${PROJECT_BINARY_DIR}"
        --examples "${PROJECT_SOURCE_DIR}/examples"
        --work "${CMAKE_CURRENT_BINARY_DIR}/examples_consume_check"
        --config "$<CONFIG>"
)
set_tests_properties(examples_consume_installed_test PROPERTIES LABELS "consume;compila_biblioteca"
    RESOURCE_LOCK "glintfx_build_dir;glintfx_nested_build")

# DEMO-1 D7: the selftest of check_examples_consume.py. Builds trees in a temp dir and answers the cmake steps with a
# double; one subprocess (the script with no argument, exit 2). The executor requires exit 0 and the exact line with
# the control count: dropping a control is a visible change, never a silent one.
add_test(
    NAME check_examples_consume_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 24 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_examples_consume.py" --selftest
)
set_tests_properties(check_examples_consume_selftest PROPERTIES LABELS selftest)

# DEMO-1 D5b (D-W8-75, D-W8-125): the DRIVER of the Windows capture of one example, first_window,
# shapes, textures or sprite_shadows (tests/tools/run_example_capture_win32.py, its table opened by R2D-SHAPES S6,
# D-W8-1081). Its
# --selftest needs no Windows, no tool and no window: a tool double writes the capture files and the
# REAL helpers (raw_to_png.py, image_probe.py) judge them. Python, so it runs on every system (no parity
# exception). The executor requires exit 0 and the exact line with the control count: dropping a control
# is a visible change, never a silent one. The real runs (first_window, shapes, textures and sprite_shadows on
# Windows) are
# registered further down; this is only the selftest.
add_test(
    NAME run_example_capture_win32_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 61 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_example_capture_win32.py" --selftest
)
# FAIL_REGULAR_EXPRESSION: a MEASURED or SCANCOUNT line in the selftest output fails it. The value and its rule
# (anything but a letter, a digit or '_' after the word) live in tests/tools/measured_leak_filter.cmake (D-W8-200).
set_tests_properties(run_example_capture_win32_selftest PROPERTIES LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "${GLINTFX_MEASURED_LEAK_FILTER}")

# Packager layout gate (FIX-CONSUMO-2, achado QA-4): proves
# find_package(glintfx) resolves a Debian-multiarch-style install
# (CMAKE_INSTALL_LIBDIR and CMAKE_INSTALL_INCLUDEDIR both non-default),
# the scenario the original auditoria (A2/A6) named. The same install
# also proves that the exported target set (glintfxTargets.cmake)
# tracks the non-default include directory (achado QA-1), and that
# LICENSE and STEAMWORKS-EXCEPTION.md are installed together. Configures
# and installs a FRESH glintfx build of its own (the install dirs are
# fixed at glintfx's own configure time). POSIX sh; same declared
# downgrade as the other consumption gates above.
if(UNIX)
    # glintfx-nested-build: heavy - monta um CMake + Ninja inteiro num diretorio temporario (35 a 115 s serial, medido pelo CTO no run 36202987723); trinco PROVISORIO, vira `PROCESSORS n` medido na etapa 3 da A5
    add_test(
        NAME install_packager_layout_test
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_install_packager_layout.sh"
            "${PROJECT_SOURCE_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/package"
            "${CMAKE_CXX_COMPILER}"
    )
    set_tests_properties(install_packager_layout_test PROPERTIES LABELS "consume;compila_biblioteca;montagem_propria" RESOURCE_LOCK glintfx_nested_build)
    # TIMEOUT override, MEASURED not guessed (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep
    # are written at embed_win_test): ***Timeout 120.68 sec on "Arch - estatico" (run 38247951304,
    # a killed process, not used as a time); worst completed time 67.19 s ("Clang (Fedora -
    # segundo compilador, compartilhado)", run 38659724788); rule 4: 3 x 67.19 = 201.57 -> 210 s.
    set_tests_properties(install_packager_layout_test PROPERTIES TIMEOUT 210)
endif()

# GL-CODEGEN-HOST-TOOL H-5 (D-11 of docs/plano-fecho-w7b.md, the Qt 6
# QT_HOST_PATH dor that gate's own header cites): controls of the check
# that none of GLINTFX_GL_CODEGEN_EXECUTABLE/GLINTFX_HOST_CXX_COMPILER/
# etc. leak into the INSTALLED glintfx-config.cmake or glintfx.pc. The
# real install it scans is the one of pkgconfig_validate_test below.
# glintfx-blob: fora - monta CMake + Ninja de fixtura (pesado); coberto pelo ctest do preci

add_test(
    NAME gl_codegen_host_leak_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_gl_codegen_host_leak.py" --selftest
)
set_tests_properties(gl_codegen_host_leak_selftest PROPERTIES
    LABELS selftest
    FAIL_REGULAR_EXPRESSION "FALHOU")

# Output name gate (FIX-CONSUMO-3, achado QA-2-2): proves the
# OUTPUT_NAME contract in cmake/GlintfxLibrary.cmake - the compiled
# artifact basename (libglintfx.so*/libglintfx.a), not the internal
# CMake target name glintfx_library - by installing whatever this
# build's BUILD_SHARED_LIBS mode already produced into a scratch prefix
# and raw-linking (-lglintfx, no CMake, no find_package, no
# glintfx::glintfx target) against it. None of the other consumption
# gates above go through this path: they all resolve the library via
# the CMake target, so none of them would notice OUTPUT_NAME regressing.
# POSIX sh; same declared downgrade as the other consumption gates above.
if(UNIX)
    # glintfx-build-dir: escreve (RESOURCE_LOCK glintfx_build_dir) - MEDIDO 29/09/2026: `cmake --install` escreve install_manifest.txt e GlintfxPkgConfigValidateScratch/glintfx.pc no build dir
    add_test(
        NAME output_name_test
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_output_name.sh"
            "${PROJECT_BINARY_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/raw_link/main.cpp"
            "${CMAKE_CXX_COMPILER}"
    )
    set_tests_properties(output_name_test PROPERTIES LABELS consume RESOURCE_LOCK glintfx_build_dir)
endif()

# Controle do fallback de TMPDIR (GL-09, emenda de 22/10/2026): os gates de
# consumo nao caem em /tmp quando TMPDIR falta. Shell POSIX com mktemp, so Unix.
if(UNIX)
    # glintfx-blob: fora - sem forma --selftest; roda pelo ctest (tmp_fallback_selftest), que e o gate deste controle
    add_test(
        NAME tmp_fallback_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_tmp_fallback.sh"
            "${PROJECT_SOURCE_DIR}"
    )
    set_tests_properties(tmp_fallback_selftest PROPERTIES LABELS selftest)
endif()

# pkg-config gate (PKG-DIST): proves the INSTALLED glintfx.pc, not just
# the CMake package - a bare `pkg-config --cflags --libs glintfx`
# resolves and links tests/raw_link/main.cpp with no CMake and no
# find_package(glintfx) involved at all, across scenarios (default
# layout, Debian-multiarch, a malformed trailing-slash libdir, absolute
# install dirs, static mode with a load-bearing Libs.private proof, and
# a DESTDIR-staged Fedora-format install) - see check_pkgconfig.sh's
# own header for the full reasoning behind each, and for why the
# output-content validator it applies to all six is what makes the
# DESTDIR scenario possible at all (no expected path to precompute).
# POSIX sh; same declared downgrade as the other consumption gates
# above (pkg-config's own convention is Unix/Linux packaging). RAZAO
# CORRIGIDA em 06/09/2026 (docs/auditoria-decisoes-autonomas.md F3):
# this comment used to say "there is no Windows-specific coverage here
# because glintfx has no platform layer that needs Libs.private there
# yet" - false since 03/09/2026, when the win32 platform layer was
# born (cmake/GlintfxInstall.cmake's own glintfx_compute_pkgconfig_
# libs_private() now DOES compute Libs.private for it too). The real,
# remaining reason this gate stays if(UNIX): check_pkgconfig.sh itself
# hardcodes Unix artifact naming (libglintfx.so*/libglintfx.a globs) and
# DESTDIR semantics - porting it to also recognize glintfx.dll/glintfx.
# lib and Windows path conventions is its own fatia (tracked in TODO.md's
# own table, not attempted blind here without a real Windows machine to
# verify against). tests/parity_exceptions.txt's own entry for this test
# carries the same correction, with the fuller reasoning.
if(UNIX)
    # glintfx-nested-build: heavy - monta um CMake + Ninja inteiro num diretorio temporario (35 a 115 s serial, medido pelo CTO no run 36202987723); trinco PROVISORIO, vira `PROCESSORS n` medido na etapa 3 da A5
    add_test(
        NAME pkgconfig_test
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_pkgconfig.sh"
            "${PROJECT_SOURCE_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/raw_link/main.cpp"
            "${CMAKE_CXX_COMPILER}"
    )
    set_tests_properties(pkgconfig_test PROPERTIES LABELS "consume;compila_biblioteca;montagem_propria" RESOURCE_LOCK glintfx_nested_build)
    # E2c (TMPDIR-NA-ARVORE): o shell chama source_snapshot.py pelo interpretador que o configure achou.
    set_tests_properties(pkgconfig_test PROPERTIES ENVIRONMENT "GLINTFX_PYTHON3=${GLINTFX_PYTHON3_EXECUTABLE}")

    # TIMEOUT override, MEASURED not guessed (GODS_LAWS.md L-11/L-44,
    # same precedent as public_name_collision_test's own TIMEOUT 300
    # above): this test had been inheriting the SUITE-WIDE 120s default
    # (cmake/GlintfxTest.cmake's own glintfx_set_default_test_timeout())
    # until it timed out for real on "CachyOS - estatico" (run
    # 34237420599, ***Timeout 120.01 sec). PKG-WIN-INTEROP's own
    # find_program() fix (09fb92e) does not touch this test's own
    # execution path at all - the changed code is entirely inside
    # cmake/GlintfxPkgConfigValidateInstalled.cmake.in's WIN32 branch,
    # this test's own check_pkgconfig.sh never sets -DWIN32 - so this is
    # not a regression from that fatia, only a teto that was already
    # close to this test's real measured time on every Linux platform.
    #
    # Every real completion across the two most recent runs (never the
    # truncated 120.01s the timeout itself printed, which is not a
    # completion time): run 34228668830 - CachyOS estatico 115.11s,
    # CachyOS compartilhado 114.48s, Ubuntu compartilhado 114.00s, Arch
    # compartilhado 112.27s, Arch estatico 110.92s, Fedora (primario)
    # estatico 110.28s, Ubuntu estatico 108.74s, Fedora (primario)
    # compartilhado 96.01s; run 34237420599 - Arch compartilhado
    # 113.66s, Ubuntu compartilhado 107.20s, Fedora (primario) estatico
    # 106.33s, Fedora (primario) compartilhado 99.98s, CachyOS
    # compartilhado 90.89s (gh run view --job <id> --log, never
    # estimated). GODS_LAWS.md L-17 ("isolado ou padrao?"): the same
    # sweep across BOTH runs' full ctest output found this same test,
    # not CachyOS alone, already inside 20% of the 120s ceiling
    # (>=96s) on EVERY Linux platform in the matrix (Fedora, Ubuntu,
    # Arch, CachyOS) in at least one of shared/static mode - CachyOS
    # estatico was simply the first to actually cross it. No OTHER test
    # in the suite (across the same two runs' full output, Linux and
    # Windows jobs alike) reached that 96s floor except
    # public_name_collision_test, which already carries its own TIMEOUT
    # override above.
    #
    # 300s mirrors public_name_collision_test's own precedent exactly
    # (worst measured 115.11s here vs 100.62s there; ~2.6x headroom over
    # this test's own worst measured value here, the same order of
    # magnitude as that precedent's ~3x) - never widening the SUITE-WIDE
    # 120s default itself, only this one test's own budget, sized to its
    # own measured worst case.
    # SECOND TIMEOUT override, 300s -> 360s (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep
    # are written at embed_win_test): worst completed time 117.10 s ("Arch - compartilhado", run
    # 38665857294), above a third of 300 s; rule 4: 3 x 117.10 = 351.30 -> 360 s.
    set_tests_properties(pkgconfig_test PROPERTIES TIMEOUT 360)
endif()

# DISPLAY-PASSKEY-CONTROL: permanent NEGATIVE control of the display
# passkey. A consumer TU with only the public headers must compile and
# must FAIL TO LINK on glintfx::display_internal_access::get against the
# shared library (tests/tools/check_display_passkey_link.sh). Shared
# build only: measured with BUILD_SHARED_LIBS=OFF the archive carries the
# symbol and the probe links (see the script's header comment).
if(UNIX AND BUILD_SHARED_LIBS)
    # glintfx-build-dir: private-subdir - tests/display_passkey_link/ (subdiretorio proprio: so' ali o .o da sonda, o binario que nao sai e o erro do ligador)
    add_test(
        NAME display_passkey_link_test
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_display_passkey_link.sh"
            "${CMAKE_CXX_COMPILER}"
            "${PROJECT_SOURCE_DIR}/include"
            "${PROJECT_BINARY_DIR}/generated/include"
            "$<TARGET_FILE:glintfx_library>"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/display_passkey_negative_probe.cpp"
            "${CMAKE_CURRENT_BINARY_DIR}/display_passkey_link"
    )
    set_tests_properties(display_passkey_link_test PROPERTIES LABELS "consume")
    # DISPLAY-PASSKEY-CONTROL: selftest of the negative control above (the script runs against a fake
    # compiler; it needs no .so, but it sits in the same block so it is registered with its control).
    add_test(
        NAME display_passkey_link_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_display_passkey_link_selftest.sh" --selftest
    )
    set_tests_properties(display_passkey_link_selftest PROPERTIES LABELS "selftest")
endif()

# DISPLAY-PASSKEY-CONTROL, static half: the same consumer translation unit,
# linked against the STATIC archive. The shared control above says nothing
# about the archive, which has no dynamic export table. This test measures the
# static outcome and PRINTS it (LINKED or NOT LINKED, see
# tests/tools/check_display_passkey_static.sh). Whether LINKED is acceptable is
# a policy decision for the maintainer. Static build only.
if(UNIX AND NOT BUILD_SHARED_LIBS)
    # glintfx-build-dir: private-subdir - tests/display_passkey_static_link/ (own subdirectory: holds only the probe object, the binary that is not produced, and the linker error)
    add_test(
        NAME display_passkey_static_link_test
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_display_passkey_static.sh"
            "${CMAKE_CXX_COMPILER}"
            "${CMAKE_NM}"
            "${PROJECT_SOURCE_DIR}/include"
            "${PROJECT_BINARY_DIR}/generated/include"
            "$<TARGET_FILE:glintfx_library>"
            "${PROJECT_BINARY_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/display_passkey_negative_probe.cpp"
            "${CMAKE_CURRENT_BINARY_DIR}/display_passkey_static_link"
    )
    set_tests_properties(display_passkey_static_link_test PROPERTIES LABELS "consume")
    # DISPLAY-PASSKEY-CONTROL, static half: self-test of the script above. It runs
    # the real script against fake compiler, nm and pkg-config doubles.
    # glintfx-blob: fora - registered only in static mode (if(UNIX AND NOT BUILD_SHARED_LIBS)); the blob stage runs in the shared preci build, where this registration does not exist
    add_test(
        NAME display_passkey_static_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_display_passkey_static_selftest.sh" --selftest
    )
    set_tests_properties(display_passkey_static_selftest PROPERTIES LABELS selftest)
    # The self-test takes its scratch directory from TMPDIR and refuses to run without it,
    # so it never falls back to /tmp. The build tree is the directory handed to it here.
    set_tests_properties(display_passkey_static_selftest PROPERTIES ENVIRONMENT "TMPDIR=${CMAKE_CURRENT_BINARY_DIR}")
endif()

# E2c: o autoteste do auxiliar que copia a fonte para o rascunho (tests/tools/source_snapshot.py).
# D-W8-1282 (27/11/2026): saiu do if(UNIX), pois o autoteste e' Python puro e roda nos dois sistemas
# (GL-04: o mesmo comportamento em todo sistema, cada um provando). Ver source_snapshot.py para o
# que e' portavel e o unico controle que pula no Windows, declarado na saida.
add_test(
    NAME source_snapshot_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/source_snapshot.py" --selftest
)
set_tests_properties(source_snapshot_selftest PROPERTIES LABELS selftest)

# Post-install pkg-config VALIDATOR gate (PKG-VALIDATE): proves the
# install(CODE) step in cmake/GlintfxPkgConfigValidate.cmake /
# cmake/GlintfxPkgConfigValidateInstalled.cmake.in - the piece that
# runs on a PACKAGER's own machine, at `cmake --install` time, not
# only in this project's own CI - actually fires, actually resolves
# the real (including DESTDIR-staged) install location, actually
# honors both halves of its escape hatch, and fails CLOSED with a
# self-sufficient diagnostic on a real broken library artifact, a
# real missing glintfx.pc, a real missing header tree, and a
# hand-assembled empty-Cflags/Libs fixture (GODS_LAWS.md GL-40), while
# degrading to a WARNING (not a FATAL_ERROR) when pkg-config itself is
# absent from PATH - see check_pkgconfig_validate.py's own header for
# the scenarios it actually exercises. The "eight" this
# comment used to claim was stale prose, never updated after
# PKG-WIN-SCOPE/PKG-NATIVE grew the file; the count now lives in the
# script's own header, next to the list it is derived from. This is a
# DIFFERENT claim than pkgconfig_test above: that gate proves
# glintfx.pc's CONTENT is correct across six layouts OUR OWN CI
# enumerates; this one proves the VALIDATOR ITSELF, which is designed
# to reach layouts neither pkgconfig_test nor any of this project's CI
# jobs ever try (GODS_LAWS.md LEI ZERO: the base of consumers is
# public and unknown).
#
# ENSINANDO O VALIDADOR (GODS_LAWS.md GL-04, decisao do lider,
# 04/09/2026). O historico importa aqui porque ha uma decisao MORTA no
# caminho: em 27/08 o CTO decidiu, em modo autonomo, tornar o glintfx.pc
# um artefato so de Unix; o LIDER REVERTEU no mesmo dia, verbatim - "O
# .pc volta a ser instalado no Windows, e decidimos juntos o que fazer
# com o validador que reprova instalacao boa". Levada a ele em
# 04/09/2026, a decisao foi ENSINAR o verificador a reconhecer o nome do
# artefato em cada sistema. Nao um segundo validador so para Windows,
# nao deixar o Windows sem validacao: um validador so, ensinado.
#
# PORTED from POSIX sh (tests/tools/check_pkgconfig_validate.sh,
# if(UNIX)-guarded since 27/08/2026, never exercised on the Windows CI
# job at all) to python3 and registered here WITHOUT a system guard -
# same GATE-TREE-PARITY shape as blank_install_dir_rejected_test and
# layers_test above. The port's own closed LIBRARY_ARTIFACT_PATTERNS
# list (three names - libglintfx.so*, libglintfx.a, glintfx.lib -
# duplicated from cmake/GlintfxPkgConfigValidateInstalled.cmake.in's own
# glintfx_pkgconfig_library_glob_patterns(), which globs all three with
# NO platform filter) is what actually closes the Windows gap: the
# retired .sh's own artifact-removal step only ever searched for the two
# Unix names, so on a real Windows install it would have found NOTHING
# to delete and the broken-library control would have passed without
# ever biting. The port reproves outright when that removal count comes
# up zero (GODS_LAWS.md GL-40), instead of trusting a later assertion to
# catch it by accident. The old .sh is deleted in the same fatia.
# glintfx-nested-build: heavy - monta um CMake + Ninja inteiro num diretorio temporario (35 a 115 s serial, medido pelo CTO no run 36202987723); trinco PROVISORIO, vira `PROCESSORS n` medido na etapa 3 da A5
add_test(
    NAME pkgconfig_validate_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_pkgconfig_validate.py"
        "${PROJECT_SOURCE_DIR}"
        "${CMAKE_CXX_COMPILER}"
)
set_tests_properties(pkgconfig_validate_test PROPERTIES LABELS "consume;compila_biblioteca;montagem_propria" RESOURCE_LOCK glintfx_nested_build)
# TIMEOUT override, MEASURED not guessed (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep are
# written at embed_win_test): worst completed time 116.84 s ("Windows - estatico", run
# 38672501272), 97% of the 120 s default; rule 4: 3 x 116.84 = 350.52 -> 360 s.
set_tests_properties(pkgconfig_validate_test PROPERTIES TIMEOUT 360)
# The same install is also scanned for GL-CODEGEN-HOST-TOOL variables
# (H-5). REQUIRED_FILES names the imported check, so tools/ci/seletor.py
# selects this test when that script changes.
set_tests_properties(pkgconfig_validate_test PROPERTIES
    REQUIRED_FILES "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_gl_codegen_host_leak.py")

# --selftest: pure logic controls (normalize_wrapped_message's own
# wrap-immunity across a range of widths - the fix that also closes the
# unconserted line 482 the ASSERT-WRAP item names, since normalization
# is now applied to EVERY cmake-output comparison in the file instead of
# being chosen point by point - the closed LIBRARY_ARTIFACT_PATTERNS
# enumeration, find/remove_library_artifacts, and rewrite_libdir_line).
# No cmake configure, no compiler, no real install needed. Same shape
# blank_install_dir_rejected_selftest already established.
# glintfx-blob: fora - monta CMake de fixtura e valida .pc instalado (pesado); coberto pelo ctest do preci
add_test(
    NAME pkgconfig_validate_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_pkgconfig_validate.py" --selftest
)
set_tests_properties(pkgconfig_validate_selftest PROPERTIES LABELS selftest)

# Blank install-dir gate (adversarial review round 3, PKG-DIST task 3):
# proves CMAKE_INSTALL_LIBDIR/CMAKE_INSTALL_INCLUDEDIR are refused at
# CONFIGURE time when empty or whitespace-only
# (glintfx_require_nonblank_install_subdir, cmake/GlintfxInstall.cmake) -
# blank is never a legitimate layout (it collapses some install()
# destinations to the filesystem root, confirmed live before the
# guard existed), unlike a malformed-but-nonblank value, which still
# names a real layout somewhere and is handled by the pkg-config gate
# above instead of refused.
#
# INSTALL-PARITY-WIN (GODS_LAWS.md GL-04, decisao do lider: "O
# comportamento deve ser igual em qualquer OS"): PORTED from POSIX sh
# (tests/tools/check_blank_install_dir_rejected.sh, if(UNIX)-guarded,
# never exercised on Windows) to python3 and registered here WITHOUT a
# system guard - same GATE-TREE-PARITY shape as public_name_collision_
# test/layers_test above. The old .sh is deleted in the same fatia.
#
# ${CMAKE_CXX_COMPILER} passed through explicitly (same pattern as
# pkgconfig_test above): the script's own nested `cmake -S -B` is a
# SECOND, independent configure of the whole glintfx tree, and
# project(glintfx LANGUAGES CXX) at CMakeLists.txt:18 resolves the
# compiler before glintfx_require_nonblank_install_subdir ever runs -
# so that nested configure needs its own -DCMAKE_CXX_COMPILER, it does
# not inherit this one's. Confirmed live (GODS_LAWS.md GL-14, container
# only): on the Ubuntu CI job, which installs ONLY g++-14 (no plain
# c++/g++ symlink), the un-pinned nested configure failed with "No
# CMAKE_CXX_COMPILER could be found" before ever reaching the blank-var
# guard - a false negative that hid the real assertion this test
# exists to make.
# glintfx-nested-build: heavy - gemeo de forma do libdir_includedir_mix_rejected_test (L-17): quatro configures CMake aninhados com o compilador real; mediu 33,4 s (5,3 vezes a mediana de 6,3 s dos 45 runs verdes) no Windows estatico do run 39546765562, abaixo da regua de 40 s por 7 s; trinco pelo RECURSO que o teste usa, fora da MEASURED_HEAVY (que so' leva medido acima de 40 s)
add_test(
    NAME blank_install_dir_rejected_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_blank_install_dir_rejected.py"
        "${PROJECT_SOURCE_DIR}"
        "${CMAKE_CXX_COMPILER}"
)
set_tests_properties(blank_install_dir_rejected_test PROPERTIES LABELS consume RESOURCE_LOCK glintfx_nested_build)

# --selftest: pure text-processing controls (classify_configure_result,
# normalize_wrapped_message) - no nested cmake configure, no compiler
# needed. Closes the same "own gate never proved against itself" gap
# layers_selftest/public_name_collision_selftest already closed for
# their siblings (GODS_LAWS.md GL-40).
# glintfx-blob: fora - roda cmake --install de fixtura (pesado); coberto pelo ctest do preci
add_test(
    NAME blank_install_dir_rejected_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_blank_install_dir_rejected.py" --selftest
)
set_tests_properties(blank_install_dir_rejected_selftest PROPERTIES LABELS selftest)

# Mixed absolute/relative libdir/includedir gate (PKG-LIBDIR-MIX, achado
# colateral de 27/08/2026, pre-existente): proves CMAKE_INSTALL_LIBDIR
# and CMAKE_INSTALL_INCLUDEDIR are refused at CONFIGURE time when one is
# ABSOLUTE and the other is RELATIVE
# (glintfx_require_consistent_libdir_includedir_kind, cmake/GlintfxInstall.cmake) -
# that mix bakes glintfx.pc's `prefix=` from CMAKE_INSTALL_LIBDIR's
# absoluteness alone, so an install-time --prefix override moves only
# the relative half and the .pc ends up pointing at a directory that is
# not there. The two SAME-kind combinations (both absolute, both
# relative - the common, GNUInstallDirs-default case) are proven to
# stay unaffected in the same run. Same GATE-TREE-PARITY shape as
# blank_install_dir_rejected_test above: unguarded by platform
# (GODS_LAWS.md GL-04), resolved via GLINTFX_PYTHON3_EXECUTABLE.
# glintfx-nested-build: heavy - quatro configures CMake aninhados com o compilador real (um por cenario), um build aninhado em miniatura; mediu 41,3 s no Windows estatico do run 39546765562 (6,1 a 23,9 s, mediana 9,7 s, nos 45 runs verdes), onde a regua de 40 s do ctest_aggregate.py reprovou; trinco por MEDICAO (MEASURED_HEAVY em check_ctest_parallel_policy.py)
add_test(
    NAME libdir_includedir_mix_rejected_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_libdir_includedir_mix_rejected.py"
        "${PROJECT_SOURCE_DIR}"
        "${CMAKE_CXX_COMPILER}"
)
set_tests_properties(libdir_includedir_mix_rejected_test PROPERTIES LABELS consume RESOURCE_LOCK glintfx_nested_build)

# --selftest: pure text-processing controls (classify_configure_result)
# - no nested cmake configure, no compiler needed. Same
# "own gate never proved against itself" closure as
# blank_install_dir_rejected_selftest above (GODS_LAWS.md GL-40).
# glintfx-blob: fora - roda cmake --install de fixtura (pesado); coberto pelo ctest do preci
add_test(
    NAME libdir_includedir_mix_rejected_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_libdir_includedir_mix_rejected.py" --selftest
)
set_tests_properties(libdir_includedir_mix_rejected_selftest PROPERTIES LABELS selftest)

# Macro-balance gate (TODO.md HDR-MACRO-BALANCE, GODS_LAWS.md GL-40):
# proves every "#define" a public header under PROJECT_SOURCE_DIR/include
# introduces is "#undef"'d in the SAME file, closing the exact gap the
# 27/08/2026 adversarial review found by experiment (removing
# include/glintfx/gfss/token.hpp's own outer #undef and watching the
# full -Werror build and suite pass 47/47 anyway - see
# check_macro_balance.py's own header comment for the two designs
# measured before choosing a pure text scan over a compiler-based
# `-dM` diff, and why the compiler-based one hits a hard MSVC-parity
# wall check_public_name_collision.py's own NAMES-PARITY-WIN research
# already documented). Pure Python, zero subprocess spawn (GODS_LAWS.md
# L-11), unguarded by platform (GATE-TREE-PARITY, GODS_LAWS.md GL-04) -
# text scanning has no per-OS mechanism to diverge.
add_test(
    NAME macro_balance_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_macro_balance.py"
        "${PROJECT_SOURCE_DIR}/include"
)
set_tests_properties(macro_balance_test PROPERTIES LABELS consume)

add_test(
    NAME macro_balance_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_macro_balance.py" --selftest
)
set_tests_properties(macro_balance_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Loop-callback-truths gate (TODO.md LOOP-CALLBACK-THROW,
# docs/plano-loop-callbacks.md sec. 5.0 item 4, GODS_LAWS.md
# L-36/GL-40): the leader made "well commented, in the code AND the
# documentation" a criterion of ACCEPTANCE for this fix
# (DECISOES_AUTONOMAS.md D-091010) - this is the mechanical proof that
# criterion is met, a closed list of anchor phrases each tied to the
# exact symbol/section it governs (see check_loop_callback_truths.py's
# own header comment for the two anchor kinds and why "somewhere in
# the file" is never enough). Pure Python, text only, unguarded by
# platform (GATE-TREE-PARITY, GODS_LAWS.md GL-04) - same reasoning as
# macro_balance_test right above.
add_test(
    NAME loop_callback_truths_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_loop_callback_truths.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(loop_callback_truths_test PROPERTIES LABELS consume)

add_test(
    NAME loop_callback_truths_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_loop_callback_truths.py" --selftest
)
set_tests_properties(loop_callback_truths_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Environment-fact sweep gate (TODO.md GATE-ENV-SWEEP, GODS_LAWS.md
# GL-40): closed enumeration of tests/tools/, tests/container/, cmake/,
# tools/ci/ and .github/workflows/ci.yml, requiring every use of a
# closed, named vocabulary of machine-fact primitives (tool
# availability, core count, JSON list order, null-vs-empty-array,
# CRLF line endings, "compiler available" conflated with "concept
# exists on this platform") to carry a nearby declaration comment -
# see check_env_sweep.py's own header comment for the real incidents
# (`_KNOWN_INCIDENTS` in that file - count not fixed here, GODS_LAWS.md
# CLAUDE.md "DOC-ESTADO") this gate is calibrated against, and for why
# the signal vocabulary is keyed on
# named remedy functions rather than generic primitives (measured live:
# the generic form fired on eleven UNRELATED, safe uses across the
# real tree - GODS_LAWS.md GL-40's own warning against a heuristic that
# produces noise nobody reads). Pure Python, zero subprocess spawn,
# unguarded by platform - same GATE-TREE-PARITY shape as
# macro_balance_test above.
add_test(
    NAME env_sweep_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_env_sweep.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(env_sweep_test PROPERTIES LABELS consume)

# The --selftest here also runs calibrate_against_known_incidents()
# against the REAL project tree (never a fixture) - see
# check_env_sweep.py's own selftest_calibration_control() - so this
# case is deliberately NOT hermetic like the other *_selftest cases in
# this file; it depends on PROJECT_SOURCE_DIR still containing the
# historical markers `_KNOWN_INCIDENTS` calibrates against.
add_test(
    NAME env_sweep_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_env_sweep.py" --selftest
)
set_tests_properties(env_sweep_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# preci.sh selftest gate (FUND-4): proves the LOCAL quality gate proves
# itself with its own controls (clean fixture passes, dirty fixture is
# reproved, empty directory fails the enumeration floor - see
# tools/preci.sh and tests/preci_fixtures/). Registered ONLY when the
# three tools tools/preci.sh's cheap stages need are actually present
# (clang-format, clang-tidy, cppcheck): the four Linux CI matrix jobs in
# `linux` (Fedora/Ubuntu/Arch/CachyOS) install a plain C++ toolchain, not
# the LLVM tooling - registering this test unconditionally would turn a
# missing tool on those jobs into a spurious ctest failure that has
# nothing to do with the code. The dedicated `lint` CI job (Fedora 44,
# GODS_LAWS.md GL-04 primary target) DOES install the three tools, and a
# developer's own machine typically has them too (TESTES.md T15.0); both
# get this test for free. POSIX sh (bash); same declared Windows
# downgrade as every other gate in this file.
if(UNIX)
    find_program(GLINTFX_CLANG_FORMAT_EXE clang-format)
    find_program(GLINTFX_CLANG_TIDY_EXE clang-tidy)
    find_program(GLINTFX_CPPCHECK_EXE cppcheck)
    if(GLINTFX_CLANG_FORMAT_EXE AND GLINTFX_CLANG_TIDY_EXE AND GLINTFX_CPPCHECK_EXE)
        # glintfx-blob: fora - roda tools/preci.sh --selftest, que exige clang-format/clang-tidy/cppcheck e docker
        add_test(
            NAME preci_selftest
            COMMAND "${PROJECT_SOURCE_DIR}/tools/preci.sh" --selftest
        )
        set_tests_properties(preci_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    else()
        message(STATUS
            "preci_selftest not registered: clang-format/clang-tidy/cppcheck "
            "not all found (TESTES.md T15.0 installs them)."
        )
    endif()
endif()

# README volatile-numbers gate (decisao do CTO, mesma fatia do conserto
# de link WIN-WINDOW/X-2): a narrativa de paridade dos dois paragrafos
# acima ja apodreceu TRES vezes em tres commits - uma vez pega pelo gate
# irmao que existia aqui (check_readme_test_count.py, a frase "has N
# registered cases..."), duas vezes NAO pegas por nada (o "Linux's 90",
# o "88", uma contagem obsoleta de pares renomeados contra os 19 apelidos reais em tests/
# parity_aliases.txt, uma contagem obsoleta de controles contra os 38 que check_dep_
# zero.py realmente declara, uma mensagem de programa citada em ingles
# que ele nunca imprimiu, e por fim o proprio par de numeros "116/114" e
# "114/114" - nenhuma sessao deste projeto tem toolchain MSVC a mao, e o
# numero do Windows sempre foi deduzido, nunca medido). O CTO recusou um
# parser mais esperto da prosa (precisaria de uma ancora por numero, e
# nove ancoras tornam a prosa refem do portao - precedente citado: o
# version-sync do ecossistema Rust, que confere token de forma fixa,
# nunca prosa livre). A saida escolhida, levada ate o fim em 06/09/2026:
# a narrativa para de citar QUALQUER numero, o gate irmao acima e
# APOSENTADO (GODS_LAWS.md L-67: revogado e apagado, nao arquivado -
# ver o historico git deste arquivo para o texto antigo), e este portao
# reprova qualquer digito que volte a aparecer na narrativa, fora das
# duas isencoes que restam no proprio check_readme_volatile_numbers.py
# (spans entre crases, e citacoes L-NN). Registrado SEM guarda de
# plataforma (GODS_LAWS.md GL-04): este portao le texto, nao constroi
# nada, nao ha razao para rodar em so um SO.
add_test(
    NAME readme_volatile_numbers_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_readme_volatile_numbers.py"
        "${PROJECT_SOURCE_DIR}/README.md"
)
set_tests_properties(readme_volatile_numbers_test PROPERTIES LABELS consume)

add_test(
    NAME readme_volatile_numbers_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_readme_volatile_numbers.py" --selftest
)
set_tests_properties(readme_volatile_numbers_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CLAUDE.md "Estado atual do repositorio" volatile-number gate (item
# novo do lider, 06/09/2026 - docs/auditoria-decisoes-autonomas.md F2,
# decisao de 25/08 de nao criar portao mecanico para isto, que ja
# reincidiu quatro vezes no README antes de check_readme_volatile_
# numbers.py acima existir). Escopo deliberadamente estreito - so' a
# secao que a propria CLAUDE.md declara "nao carrega contador" (ver
# check_claude_md_state_numbers.py's own header para a razao completa
# de nao escanear o documento inteiro). Registrado SEM guarda de
# plataforma (GODS_LAWS.md GL-04): le texto, constroi nada.
add_test(
    NAME claude_md_state_numbers_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_claude_md_state_numbers.py"
        "${PROJECT_SOURCE_DIR}/CLAUDE.md"
)
set_tests_properties(claude_md_state_numbers_test PROPERTIES LABELS consume)

add_test(
    NAME claude_md_state_numbers_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_claude_md_state_numbers.py" --selftest
)
set_tests_properties(claude_md_state_numbers_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# AUDITORIAS.md capitulo 9 freshness gate (AUDCAP9-FRESHNESS-GAP,
# TODO.md INBOX, achado do inventario de exercicio da onda W3,
# 19/09/2026): DOC-AUDCAP9 corrigiu texto obsoleto naquele capitulo uma
# unica vez a mao (28/08/2026) e nada mecanico ficou vigiando-o depois -
# os dois gates de frescor acima (README/CLAUDE.md) nunca olharam para
# AUDITORIAS.md. Escopo deliberadamente estreito ao capitulo 9 (o
# capitulo cita numero legitimo o tempo todo - "capitulo 2 e 3", "nove
# capitulos" - um escaneamento de digito cru como os dois gates acima
# produziria falso positivo aos montes; ver o cabecalho do proprio
# script para os tres fatos concretos que de fato apodrecem ali: nomes
# de job entre crases, contagem por extenso da lista de jobs, e as
# proprias promessas "confira com `grep ...`" do capitulo, executadas de
# verdade contra a arvore). Registrado SEM guarda de plataforma
# (GODS_LAWS.md GL-04): le texto e executa grep-equivalente em Python
# puro, sem depender do binario `grep` no PATH do job `windows`.
add_test(
    NAME audcap9_freshness_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_auditorias_cap9_freshness.py"
        "${PROJECT_SOURCE_DIR}/docs/manuals/AUDITORIAS.md"
)
set_tests_properties(audcap9_freshness_test PROPERTIES LABELS consume)

add_test(
    NAME audcap9_freshness_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_auditorias_cap9_freshness.py" --selftest
)
set_tests_properties(audcap9_freshness_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# README.md "On Windows" build-recipe freshness gate (README-WIN-DRIFT-GAP,
# TODO.md INBOX, achado correlato do inventario de exercicio da onda
# W3-B, 19/09/2026): a sincronia entre a receita manual do README e o
# job `windows` do ci.yml foi conferida a mao uma unica vez (28/08/2026)
# e nunca mais - se o ci.yml mudar, o README fica pra tras em silencio.
# Nao e' o mesmo desenho de check_readme_volatile_numbers.py (prosa
# livre sem digito, escopo largo): aqui a prosa e' free-form de
# proposito (narra o PORQUE do Ninja/vcvarsall) e nao pode ser diffada
# palavra a palavra sem reprovar por parafrase; o gate verifica so' as
# TRES ancoras fixas que o proprio paragrafo cita entre aspas/crases
# (nome do passo, marcador de comentario, "Ninja exclusively") - ver o
# cabecalho do proprio script para a razao completa de nao tentar mais
# que isso. Registrado SEM guarda de plataforma (GODS_LAWS.md GL-04): le
# dois arquivos de texto, nao builda nada.
add_test(
    NAME readme_windows_build_anchors_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_readme_windows_build_anchors.py"
        "${PROJECT_SOURCE_DIR}/README.md"
        "${PROJECT_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(readme_windows_build_anchors_test PROPERTIES LABELS consume)

add_test(
    NAME readme_windows_build_anchors_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_readme_windows_build_anchors.py" --selftest
)
set_tests_properties(readme_windows_build_anchors_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Pre-commit hook chain gate (TODO.md INBOX drenagem 06/09/2026,
# GODS_LAWS.md L-36/GL-40): tools/git-hooks/pre-commit is a plain text
# file this repository's own tree can read directly, so this gate reads
# the VERSIONED source and reproves the moment check_dep_zero.py's own
# `--staged` invocation or check_spdx.py's own invocation stops
# appearing in it - the exact regression that let seven files land
# without an SPDX header while nothing local ever noticed (the hook had
# never chained the license gate at all, on top of never having been
# installed in that clone - install.sh's own header explains why THAT
# half can never be checked from inside the tree). Registered WITHOUT a
# platform guard (GODS_LAWS.md GL-04): this portao reads text, builds
# nothing, no reason to run on only one OS.
add_test(
    NAME precommit_hook_chain_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_precommit_hook_chain.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(precommit_hook_chain_test PROPERTIES LABELS consume)

add_test(
    NAME precommit_hook_chain_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_precommit_hook_chain.py" --selftest
)
set_tests_properties(precommit_hook_chain_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Long-dash-in-public-documentation gate (TODO.md item DASH-PUBDOC,
# docs/decisoes-inbox-tres.md SS3, GODS_LAWS.md L-32): the global hook
# that enforces "nunca em-dash em texto user-facing"
# (~/.claude/hooks/no_mdash.py / ~/.claude/githooks/no_mdash_staged.py)
# classifies "public" by name/folder and never runs on the server nor
# travels with a clone - it does not know this project's own GL-21
# ("documento se decide pelo LEITOR") and does not match `docs/*.md`.
# SAME SHAPE as spdx_test/precommit_hook_chain_test immediately above:
# registered UNGUARDED (this portao reads text, builds nothing, no
# reason to run on only one OS - GODS_LAWS.md GL-04), so it runs inside
# the SAME ctest invocation the five platforms already execute, and is
# exercised by tools/preci.sh's own ctest stage with no dedicated
# preci.sh stanza (same as spdx_test/vendor_purity_test/readme_
# volatile_numbers_test, none of which get one either).
add_test(
    NAME dash_pubdoc_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dash_pubdoc.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(dash_pubdoc_test PROPERTIES LABELS consume)

add_test(
    NAME dash_pubdoc_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_dash_pubdoc.py" --selftest
)
set_tests_properties(dash_pubdoc_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Version-vs-tag gate (TODO.md item VERSION-TAG-SYNC, 5.33, WM1;
# GODS_LAWS.md do projeto GL-26/GL-23; ESCOPO.md SS3 tem a regra por
# extenso). O defeito medido: em 10/09/2026 `project(glintfx VERSION
# ...)` ainda declarava 0.3.0.0 com sete etiquetas ja publicadas em
# cima (v0.3.1.0 ate v0.3.7.0) - nenhum portao via a etiqueta,
# version_test so prova header==macros==string em runtime, nunca a
# tag. check_version_matches_tag.py le a versao declarada no HEAD
# (`git show`, nunca o working tree sujo) e compara com a etiqueta
# `vA.B.C.D` que aponta para HEAD (igualdade nos quatro componentes,
# decisao do lider) ou, sem etiqueta em HEAD, com a mais alta
# alcancavel (declarada >= etiqueta, nunca comparacao de string).
#
# Registrado SEM guarda de `.git` (diferente do que um plano anterior
# cogitou): o proprio script trata "nao e repositorio git" como PULO
# DECLARADO, nunca fatal (um tarball de consumidor com
# GLINTFX_BUILD_TESTS=ON so ve esta linha passar, nunca falhar) -
# ver o cabecalho do script. Sem guarda de plataforma tambem
# (GODS_LAWS.md GL-04 do projeto): le git e texto, roda igual nos
# cinco alvos.
add_test(
    NAME version_matches_tag_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_version_matches_tag.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(version_matches_tag_test PROPERTIES LABELS consume)

# glintfx-nested-build: heavy - o --selftest cria repositorios git temporarios, processo por controle, e mediu 64,2 s no Windows estatico (6,6 a 10,4 s nos runs verdes); trinco por MEDICAO (run 37515318202, Windows estatico, onde a regua de 40 s do ctest_aggregate.py reprovou; MEASURED_HEAVY em check_ctest_parallel_policy.py), vira `PROCESSORS n` medido
add_test(
    NAME version_matches_tag_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_version_matches_tag.py" --selftest
)
set_tests_properties(version_matches_tag_selftest PROPERTIES LABELS "selftest;ferramenta_ci" RESOURCE_LOCK glintfx_nested_build)

# Changelog-vs-tag gate (TODO.md item CHANGELOG-TAG-GATE, WM13; GODS_LAWS.md
# do projeto GL-40 piso de varredura). O defeito medido: o CHANGELOG.md
# ficou atras das marcas publicadas duas vezes (sete versoes depois de
# 0.3.0.0, e 0.4.1.0 a 0.5.2.0). check_changelog_matches_tags.py exige uma
# secao `## [X]` para cada etiqueta `vX` alcancavel de HEAD, os links de
# comparacao do rodape conferidos, e piso nao vazio. Clone raso sem
# etiqueta e pulo declarado, igual ao portao de versao acima.
add_test(
    NAME changelog_matches_tags_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_changelog_matches_tags.py"
        --check "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(changelog_matches_tags_test PROPERTIES LABELS "consume;so_rodada_completa")

add_test(
    NAME changelog_matches_tags_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_changelog_matches_tags.py" --selftest
)
set_tests_properties(changelog_matches_tags_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Rounding-order gate (TODO.md GATE-LLROUND-ORDER, GODS_LAWS.md GL-20/
# L-36/GL-40): closed static check that every llround/lround/round/
# nearbyint/rint call under src/ and include/ is either guarded by a
# std::clamp(...) nested in its OWN argument expression (src/core/
# color.cpp, src/gfss/color_parse.cpp) or preceded, in the SAME
# function body, by a comparison of its OWN argument against BOTH
# std::numeric_limits<...>::max()/::min() (src/core/time.cpp) - never
# satisfied by ANY comparison merely being present (see check_round_
# order.py's own header comment for the loophole this closes and the
# negative controls in --selftest that prove it: wrong variable,
# and untied to numeric_limits). Reproduces the 28/08/2026 finding this
# item is named after (moving the rounding call to BEFORE the range
# comparisons left the WHOLE suite green, ASan/UBSan included, because
# the defect lives inside glibc's own uninstrumented std::llround()) -
# --selftest's own calibration control requires the check to still
# pass against this project's REAL tree. Pure Python, zero subprocess
# spawn, unguarded by platform - same GATE-TREE-PARITY shape as
# macro_balance_test/env_sweep_test above.
add_test(
    NAME round_order_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_round_order.py"
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(round_order_test PROPERTIES LABELS consume)

add_test(
    NAME round_order_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_round_order.py" --selftest
)
set_tests_properties(round_order_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# PARITY-GATE (TODO.md, GODS_LAWS.md GL-04/L-36/GL-40): the mechanical
# gate this item exists to build - confronts the ctest inventory
# (`ctest -N`, GODS_LAWS.md L-45) two systems actually register,
# reproving any test name present on one side and absent on the other
# UNLESS tests/parity_exceptions.txt (a genuine, permanent-or-tracked
# absence) or tests/parity_aliases.txt (the same coverage under a
# different name) accounts for it. The rule this item is named after:
# an exception pointing at a TODO.md item already marked concluded
# reproves ("concluido sem par") - see check_test_parity.py's own
# header for the ten real names that trip exactly this today (their
# Windows-side proof runs as a raw PowerShell CI step, never
# registered as ctest, so this gate cannot see it - a real,
# unresolved finding, not a bug in this gate).
#
# Only --selftest is wired here: the REAL --compare invocation needs
# the Linux and Windows CI legs' own `ctest -N` inventories, which
# only exist as build artifacts inside a live CI run (see the `parity`
# job in .github/workflows/ci.yml) - a single local ctest run has only
# ITS OWN platform's inventory, never the other leg's, so it cannot
# self-compare. --selftest proves the comparison LOGIC itself (the
# required red controls plus the alias/SEM-PENDENCIA edge
# cases) with synthetic fixtures, the same shape check_readme_test_
# count.py's own --selftest already uses for cross-platform sentences
# it cannot observe locally either. Unguarded by platform - same
# GATE-TREE-PARITY shape as every other python3 gate in this file.
# CI-SPLIT-PER-OS A3a (D-A12, docs/plano-ci-split-per-os.md): fonte
# unica de sistemas (tools/ci/systems.txt), carregada por ci_systems.py
# - biblioteca importada por check_test_parity.py e check_measured_
# parity.py. D1 (achado do main, GODS_LAWS.md GL-40): --selftest so'
# usa fixtura em memoria, NUNCA toca tools/ci/systems.txt - o unico
# controle contra o arquivo real e' o --check abaixo, um add_test
# SEPARADO (D-A12 parte e), pra A7 acrescentar uma distro sem mudar o
# resultado de --selftest nenhum deste projeto.
add_test(
    NAME ci_systems_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/ci_systems.py" --selftest
)
set_tests_properties(ci_systems_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# D2 (achado do main): real_main() resolve tools/ci/systems.txt a
# partir de Path(__file__), nunca do cwd - por isso este add_test NAO
# precisa de WORKING_DIRECTORY (o ctest roda a partir do diretorio de
# build por padrao, e o script encontra o arquivo real de qualquer jeito).
add_test(
    NAME ci_systems_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/ci_systems.py" --check
)
set_tests_properties(ci_systems_test PROPERTIES LABELS consume)

add_test(
    NAME test_parity_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_test_parity.py" --selftest
)
set_tests_properties(test_parity_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# PARITY-LOCAL-MIRROR I1 (TODO.md W7-C, docs/plano-w7c-adendo-
# revalidacao.md SS3.I, GODS_LAWS.md GL-04/GL-20/GL-40): o modo --textual
# roda a METADE de check_test_parity.py que nao depende do inventario
# `ctest -N` do outro sistema - a forma de cada linha de tests/
# parity_exceptions.txt e tests/parity_aliases.txt, e o item de cada
# excecao contra o Status real de TODO.md (validate_exceptions(), a
# MESMA funcao que --compare chama, reusada aqui sem copiar). Ao
# contrario de test_parity_selftest acima (so fixture sintetica), este
# caso roda contra os TRES arquivos REAIS da arvore - e por isso
# registrado SEM guarda de sistema (GODS_LAWS.md GL-04, mesma forma
# GATE-TREE-PARITY de check_wave_closure_coherence_test/dup_laws_test):
# roda igual em Linux e em Windows, porque nenhum dos tres arquivos que
# ele le e especifico de sistema. Nasceu porque a regra "excecao aponta
# para item concluido reprova" so tinha mordido no servidor ate agora
# (N2/N3 do adendo) - com este teste, uma excecao esquecida apos o
# item fechar reprova localmente e no CI de qualquer sistema, nunca so
# la.
add_test(
    NAME parity_textual_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_test_parity.py" --textual
        "${CMAKE_CURRENT_SOURCE_DIR}/parity_exceptions.txt"
        "${CMAKE_CURRENT_SOURCE_DIR}/parity_aliases.txt"
        "${CMAKE_SOURCE_DIR}/TODO.md"
)
set_tests_properties(parity_textual_test PROPERTIES LABELS consume)

# LINT-CONTAINER-SMOKES (TODO.md, GODS_LAWS.md GL-09/GL-40): puts every
# tests/container/*.cpp fixture INTO this build's compile_commands.json
# (tests/container/CMakeLists.txt's own header comment has the full
# reasoning - an OBJECT library, COMPILED ONLY, never linked, never run
# on the host, GODS_LAWS.md GL-09). if(UNIX): the fixtures are Wayland/
# EGL-only (GODS_LAWS.md GL-05), the same guard tests/container/
# CMakeLists.txt itself carries, and the same guard every other
# container-* gate below already uses.
if(UNIX)
    add_subdirectory(container)
endif()

# check_container_smokes_in_compile_db.py's OWN gate (LINT-CONTAINER-
# SMOKES): proves the OBJECT library right above actually lands every
# tracked tests/container/*.cpp in compile_commands.json - see that
# script's own header comment for the full shape of the gap it closes
# (run-clang-tidy silently skipping a fixture never in the bank) and why
# it matches by full normalized path, never by leaf name.
# alloc_counter_classify.cpp is excluded from the OBJECT library above
# on purpose (it already compiles via alloc_counter_classify_test) and
# is still expected to be found in the bank through that OTHER target -
# this gate does not care WHICH target put a file there, only that one
# did.
#
# if(UNIX): same reason as the add_subdirectory() above - the fixtures
# this gate is about exist only under that guard.
if(UNIX)
    # glintfx-build-dir: reads-only - so' le compile_commands.json (snapshot antes/depois: 0 alteracoes, 29/09/2026)
    add_test(
        NAME container_smokes_in_compile_db_test
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_container_smokes_in_compile_db.py"
            "${CMAKE_SOURCE_DIR}"
            "${CMAKE_BINARY_DIR}/compile_commands.json"
    )
    set_tests_properties(container_smokes_in_compile_db_test PROPERTIES LABELS consume)

    add_test(
        NAME container_smokes_in_compile_db_selftest
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_container_smokes_in_compile_db.py" --selftest
    )
    set_tests_properties(container_smokes_in_compile_db_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# Container fixture wiring gate (P-0, docs/plano-w6a-janela.md fatia
# 1, D-W6a-19): closes the blind spot the P-0 implementer named in
# his own report - a fixture can gain a `COPY --from=...` line in
# tests/container/Containerfile and a `docker exec` step in the
# `wayland-container` job of .github/workflows/ci.yml without anyone
# remembering to also append `echo "<nome>" >> parity_inventory.txt`
# in that same step. The job still goes green (the fixture ran), the
# job's own piso-de-varredura step still goes green (the OTHER
# fixtures already make the file non-empty), and the forgotten name
# never reaches the `parity` job's comparison - it is never a
# reported gap, it simply never entered the conversation. See tests/
# tools/check_container_fixture_inventory.py's own header for the
# full shape of the failure and the two independent sources of ground
# truth it cross-checks (Containerfile COPY lines vs. ci.yml append
# lines, both directions).
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04): registered here WITHOUT a
# system guard, same shape as dup_laws_test/spdx_test/test_parity_
# selftest above - the script only ever reads two plain-text files
# already present in any checkout (tests/container/Containerfile and
# .github/workflows/ci.yml itself), nothing OS-specific behind it, so
# it runs identically on all five platforms. Because of that, the
# name `container_fixture_inventory_test` appears identically in the
# Linux and Windows `ctest -N` inventories - no entry is needed in
# tests/parity_exceptions.txt nor tests/parity_aliases.txt for it,
# the same reason test_parity_selftest immediately above needs
# neither.
add_test(
    NAME container_fixture_inventory_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_container_fixture_inventory.py"
        --compare
        "${CMAKE_SOURCE_DIR}/tests/container/Containerfile"
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(container_fixture_inventory_test PROPERTIES LABELS consume)

add_test(
    NAME container_fixture_inventory_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_container_fixture_inventory.py" --selftest
)
set_tests_properties(container_fixture_inventory_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-STEP-SHAPE (APP-EXAMPLES, commit e743b2bc): a key repeated inside one step, or a step with no name, uses or run.
# GitHub reads a comment plus `if:`/`uses:`/`with:` with no `- name:` as keys of the PREVIOUS step; the defect reached
# the branch and the local gate did not see it. The compare run reads the real ci.yml; the selftest proves the red
# shapes (a repeated key, an orphan block, a step without a key) and the clean one.
add_test(
    NAME ci_step_shape_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_step_shape.py"
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(ci_step_shape_test PROPERTIES LABELS consume)

add_test(
    NAME ci_step_shape_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_step_shape.py" --selftest
)
set_tests_properties(ci_step_shape_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Container fixture KILL ORDER gate (13/09/2026, GODS_LAWS.md GL-04/GL-17/
# L-36/GL-40, conserto do commit 8e88ac5): a regra "fatal_error_smoke
# roda por ULTIMO entre as fixtures do container" vivia so' como
# comentario no passo "WL-DISPLAY fatia C" de .github/workflows/ci.yml.
# Comentario nao e' portao: CONTAINER-LEAK-COUNTER S4 (alloc_cycle_
# growth_smoke) foi acrescentada DEPOIS do passo que mata o compositor
# deste mesmo container, precisando dele vivo - o job real reprovou nas
# duas pernas (run 34771360899). Este gate le a mesma fonte de verdade
# que container_fixture_inventory_test acima (a linha `echo "<nome>"
# >> parity_inventory.txt` de cada passo de fixture, P-0) e reprova se
# QUALQUER fixture aparecer depois de `fatal_error_smoke` na ORDEM em
# que o job de fato as executa. Ver tests/tools/check_container_kill_
# order.py's own header para a forma completa do achado e o motivo da
# fonte de verdade escolhida.
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04): registrado sem guarda de
# sistema, mesma forma que container_fixture_inventory_test/_selftest
# acima - o script so' le .github/workflows/ci.yml, texto puro, nenhum
# Docker envolvido, entao roda identico nas cinco plataformas. Nenhuma
# entrada em tests/parity_exceptions.txt nem tests/parity_aliases.txt
# e' necessaria, pelo mesmo motivo que os dois acima nao precisam.
add_test(
    NAME container_kill_order_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_container_kill_order.py"
        --compare
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(container_kill_order_test PROPERTIES LABELS consume)

add_test(
    NAME container_kill_order_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_container_kill_order.py" --selftest
)
set_tests_properties(container_kill_order_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-SPLIT-PER-OS A2 (GODS_LAWS.md GL-04 item 3, GL-40): "um passo
# vermelho nao esconde os passos seguintes do mesmo sistema" - medido
# ao vivo no run 36036115151, 22 passos pulados atras de um vermelho
# no job wayland-container. Registrado sem guarda de sistema, mesma
# forma que container_kill_order_test acima - so' le ci.yml, texto
# puro, nenhum Docker envolvido.
add_test(
    NAME ci_step_independence_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_step_independence.py"
        --check
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(ci_step_independence_test PROPERTIES LABELS consume)

add_test(
    NAME ci_step_independence_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_step_independence.py" --selftest
)
set_tests_properties(ci_step_independence_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-SPLIT-PER-OS A5 (docs/plano-ci-split-per-os.md 4.8): politica do ctest
# paralelo (sem --repeat, grau impresso, todo add_test que recebe o build
# dir declara RESOURCE_LOCK/RUN_SERIAL ou `reads-only`). Leitura de texto
# pura; registrado sem guarda de sistema (le ci.yml e preci.sh).
add_test(
    NAME ctest_parallel_policy_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ctest_parallel_policy.py" --check
        "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
        "${PROJECT_SOURCE_DIR}/.github/workflows/ci.yml"
        "${PROJECT_SOURCE_DIR}/tools/preci.sh"
)
set_tests_properties(ctest_parallel_policy_test PROPERTIES LABELS consume)

add_test(
    NAME ctest_parallel_policy_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ctest_parallel_policy.py" --selftest
)
set_tests_properties(ctest_parallel_policy_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-SPLIT-PER-OS A5 etapa 3: comparador das 6 rodadas de calibracao (P1, P2,
# regra 4 e P3), autoteste sobre rodadas REAIS de ctest gravadas em
# tests/tools/fixtures/p1_rounds/. Python puro, sem guarda de sistema.
add_test(
    NAME ctest_p1_compare_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/ctest_p1_compare.py" --selftest
)
set_tests_properties(ctest_p1_compare_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Fixture que o .gitignore engole (ex.: build-shared/ casa `build-*/`) existe em
# disco - o preci local, que roda sobre a working tree, passa - mas nao entra no
# commit, e o CI (sobre o blob) reprova (achado do CTO, 29/09/2026, A5 etapa 3).
# Le `git ls-files -o -i` sob tests/; util onde o arquivo ignorado existe.
add_test(
    NAME ignored_fixtures_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ignored_fixtures.py" "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(ignored_fixtures_test PROPERTIES LABELS consume)

add_test(
    NAME ignored_fixtures_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ignored_fixtures.py" --selftest
)
set_tests_properties(ignored_fixtures_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# DEMO-1 D1-fix-a (D-W8-91): this file is the ONLY test registry. Fails any
# add_test()/glintfx_add_test() in code in another CMakeLists.txt or *.cmake
# (the exclusions are printed with their reason). Reads `git ls-files`, so it
# is `consume` like ignored_fixtures_test above.
add_test(
    NAME single_test_registry_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_single_test_registry.py" "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(single_test_registry_test PROPERTIES LABELS consume)

# The executor requires the exact line with the control count: dropping a control is a visible
# change, never a silent one. Python only, builds fixture trees in a temp dir.
add_test(
    NAME single_test_registry_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=check_single_test_registry.py --selftest: os 17 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_single_test_registry.py" --selftest
)
set_tests_properties(single_test_registry_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-SPLIT-PER-OS A5 etapa 3: `tools/preci.sh --blob` roda os --selftest Python sobre o
# INDICE do git (nao a working tree); o universo e' lido deste arquivo (LABELS selftest).
# CI-SPLIT-PER-OS A5 F1 (DESENHO.md 3.3): helper de FASE nas tres linguagens, mesmo formato byte a byte
# (tests/tools/fixtures/fase/). fase_py_selftest roda em todo sistema; fase_sh_selftest so' em Unix
# (bash) e fase_ps1_selftest so' no Windows (pwsh, mais abaixo), gemeos por apelido em tests/parity_aliases.txt.
add_test(
    NAME fase_py_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/fase.py" --selftest
)
set_tests_properties(fase_py_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
if(UNIX)
    add_test(
        NAME fase_sh_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/fase.sh" --selftest
    )
    # O codigo de saida e' o veredito (D-W7D-21). FAIL_REGULAR_EXPRESSION e' so' um cinto: a palavra FALHOU que o
    # selftest imprime na falha reprova o teste mesmo se um dia o rc se perder. NAO usar PASS_REGULAR_EXPRESSION
    # aqui: com ela o ctest IGNORA o rc (um OK seguido de exit 1 passaria verde, medido pelo CTO). PERDA DECLARADA:
    # a linha `pulados: <k>` do selftest fica sem conferencia ate a onda INFRA-CI.
    set_tests_properties(fase_sh_selftest PROPERTIES LABELS "selftest;ferramenta_ci"
        FAIL_REGULAR_EXPRESSION "FALHOU")
endif()

# CI-SPLIT-PER-OS A5 C1a (PLANO-C1.md): tools/contido.sh decide, por funcao pura, se um comando roda
# herdando o teto do cgroup, embrulhado num escopo novo, sem contencao (CI) ou recusado. So' Unix
# (cgroup v2 e systemd --user); a excecao de paridade com o Windows esta em tests/parity_exceptions.txt.
if(UNIX)
    add_test(
        NAME contido_selftest
        COMMAND "${PROJECT_SOURCE_DIR}/tools/contido.sh" --selftest
    )
    set_tests_properties(contido_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    # C1b: a metade que roda DENTRO do escopo; todos os casos do selftest usam o modo herdado (mata por
    # grupo de processos, nunca escreve cgroup.kill), entao rodam em qualquer cgroup, inclusive o do preci.
    # D-CI2-SELFTEST (errata sec. 16): o selftest e' feito de ESPERAS (prazos e gracas), nao de CPU, e passou de
    # 40 s (a regua de pesados do ctest_aggregate.py) sob carga no CI. Nao se encurtam os prazos (foram
    # dimensionados contra a intermitencia do D10b) e nao se finge recurso (RESOURCE_LOCK): PARTE-SE em grupos,
    # cada um uma entrada do ctest, com no maximo 12 s de parede numa maquina ociosa (medido antes de partir; o CI
    # infla o tempo ocioso em ~2,86x sob a carga paralela, 51,5 s contra 18 s, entao 20 s daria ~57 s, acima da regua de 40 s).
    # `--selftest` sem grupo roda todos, para o uso manual e para o preci; a contagem por grupo e o total saem
    # sempre (a soma dos grupos tem de igualar o total, e um grupo desconhecido da rc 2).
    # (quatro add_test literais, um por grupo: o --blob do preci le os literais, nunca um foreach)
    add_test(
        NAME contido_dentro_selftest_basico
        COMMAND "${PROJECT_SOURCE_DIR}/tools/contido_dentro.sh" --selftest basico
    )
    set_tests_properties(contido_dentro_selftest_basico PROPERTIES LABELS "selftest;ferramenta_ci")
    add_test(
        NAME contido_dentro_selftest_prazos
        COMMAND "${PROJECT_SOURCE_DIR}/tools/contido_dentro.sh" --selftest prazos
    )
    set_tests_properties(contido_dentro_selftest_prazos PROPERTIES LABELS "selftest;ferramenta_ci")
    add_test(
        NAME contido_dentro_selftest_graca
        COMMAND "${PROJECT_SOURCE_DIR}/tools/contido_dentro.sh" --selftest graca
    )
    set_tests_properties(contido_dentro_selftest_graca PROPERTIES LABELS "selftest;ferramenta_ci")
    add_test(
        NAME contido_dentro_selftest_varredura
        COMMAND "${PROJECT_SOURCE_DIR}/tools/contido_dentro.sh" --selftest varredura
    )
    set_tests_properties(contido_dentro_selftest_varredura PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# CONTIDO-ZUMBI-RESTOS (WM10): prova, num namespace de PID cujo PID 1 nao colhe zumbis, que a espera da graca
# ignora zumbi e que a sonda nua do kernel nao decide "vivo". So' Unix (unshare). Onde o host proibe o namespace
# o caso sai declarado como Skipped (rc 77, com a contagem no texto), nunca verde calado; FALHOU reprova mesmo com rc 0.
if(UNIX)
    # glintfx-blob: fora - prova de zumbi com PID namespace; roda pelo ctest (rc 77 = Skipped declarado), o blob reprova rc diferente de 0
    add_test(
        NAME prova_contido_zumbi
        COMMAND "${PROJECT_SOURCE_DIR}/tests/tools/contencao/prova_contido_zumbi.sh"
    )
    set_tests_properties(prova_contido_zumbi PROPERTIES LABELS "selftest;ferramenta_ci"
        SKIP_RETURN_CODE 77
        FAIL_REGULAR_EXPRESSION "FALHOU")
endif()

# So' em Unix (D-A27, CI do 352442e): o --blob e' estagio do preci.sh, que e' bash e nunca roda no Windows,
# e as fixtures `.sh` do selftest exigem um `bash` que o runner Windows nao tem (o `bash` de la e' o stub do
# WSL). Excecao de paridade permanente em tests/parity_exceptions.txt.
if(UNIX)
    # glintfx-armadilha: isento - so' cita virsh em fixtures inofensivas (test:///default) e roda o proprio envoltorio nos controles; escreve na arvore, nao pode rodar so' leitura
    add_test(
        NAME blob_selftests_selftest
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/blob_selftests.py" --selftest
    )
    set_tests_properties(blob_selftests_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

add_test(
    NAME preci_compare_times_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/preci_compare_times.py" --selftest
)
set_tests_properties(preci_compare_times_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

add_test(
    NAME preci_runs_blob_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/blob_selftests.py" --check-preci "${PROJECT_SOURCE_DIR}/tools/preci.sh"
)
set_tests_properties(preci_runs_blob_test PROPERTIES LABELS consume)

# CI-SPLIT-PER-OS A4 (D-A4): a trava de reexecucao (tools/ci/rerun_guard.py)
# roda o autoteste contra respostas REAIS da API do GitHub gravadas em
# tests/tools/fixtures/rerun_guard/. Python puro, sem guarda de sistema.
add_test(
    NAME rerun_guard_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/ci/rerun_guard.py" --selftest
)
set_tests_properties(rerun_guard_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# GL-42 (ordem do lider, 26/12/2026): trava de busca na web para job de CI repetido. Os
# controles rodam o proprio hook como subprocesso, com um gh falso e sem rede. Python puro.
add_test(
    NAME trava_busca_na_web_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/hooks/trava_busca_na_web.py" --selftest
)
set_tests_properties(trava_busca_na_web_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# GL-50 (ordem do lider, 26/12/2026): trava do check verde antes de etiqueta, release, merge e
# aviso no bus. Os controles rodam o proprio hook como subprocesso, contra repositorios git
# descartaveis (origem local alcancada por insteadOf, sem rede) e um gh falso escolhido por
# variavel de ambiente, nunca pelo PATH. A contagem e exata: controle perdido reprova. Python puro.
add_test(
    NAME trava_check_verde_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 88 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/hooks/trava_check_verde.py" --selftest
)
# TIMEOUT 360 = rule 4 (3 x 118.11 s, "Windows - estatico", run 52098846499, rounded up to multiples of
# 30 s). The 120 s default killed it on "Windows - compartilhado" in that run (120.01 s, not used as a
# time); Linux legs ran it in 27 to 44 s, because each control starts many git processes.
set_tests_properties(trava_check_verde_selftest PROPERTIES LABELS "selftest;ferramenta_ci" TIMEOUT 360)

# GL-51 (trava de agentes do bigtech): o autoteste do hook roda em processo proprio e exige
# a saida exata da contagem de controles; controle perdido reprova. Python puro.
add_test(
    NAME trava_agente_bigtech_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest OK: 17 controles"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/hooks/trava_agente_bigtech.py" --selftest
)
set_tests_properties(trava_agente_bigtech_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-SPLIT-PER-OS (achado 4 da revisao do CTO, 29/09/2026): o agregado
# declarados/executados/passaram/falharam dos jobs de ctest e' medido por
# este script nos dois sistemas (era `executados=$declarados`, uma
# tautologia). O autoteste inclui o mutante "teste pulado reprova".
# Registrado sem guarda de sistema: python puro, roda igual no Windows.
add_test(
    NAME ctest_aggregate_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/ctest_aggregate.py" --selftest
)
set_tests_properties(ctest_aggregate_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-SPLIT-PER-OS A3a (D-A12, docs/plano-ci-split-per-os.md): a matriz
# do ci.yml tem de bater com tools/ci/systems.txt (fonte unica), e
# nenhum slug pode ser escrito a mao no passo do job `parity` - mesma
# forma que os outros portoes de leitura pura do ci.yml.
add_test(
    NAME ci_systems_source_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_systems_source.py"
        --check
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
        "${CMAKE_SOURCE_DIR}/tools/ci/systems.txt"
)
set_tests_properties(ci_systems_source_test PROPERTIES LABELS consume)

add_test(
    NAME ci_systems_source_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_systems_source.py" --selftest
)
set_tests_properties(ci_systems_source_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-SPLIT-PER-OS A3b (docs/plano-ci-split-per-os.md secao 4.4): matriz
# enxuta so' varia nas chaves permitidas, nenhum passo fora do preparo
# bifurca por sistema, tools/ci/env/*.sh corresponde a systems.txt (so'
# familia linux - windows nao tem script proprio), e todo alvo linux
# tem entrada + passo "Piso de ferramentas".
add_test(
    NAME ci_system_uniformity_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_system_uniformity.py"
        --check
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
        "${CMAKE_SOURCE_DIR}/tools/ci/systems.txt"
        "${CMAKE_SOURCE_DIR}/tools/ci/env"
)
set_tests_properties(ci_system_uniformity_test PROPERTIES LABELS consume)

add_test(
    NAME ci_system_uniformity_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_system_uniformity.py" --selftest
)
set_tests_properties(ci_system_uniformity_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-PIN-PKG-A (D-W8-2091, ordem do CTO): portao de manifesto de pacote das
# pernas Ubuntu e Arch. O autoteste roda em todo sistema (so' a comparacao
# pura, com fixtures em memoria); o piso confere que nenhum manifesto ficou
# vazio e que o carimbo da onda tem formato valido (GODS_LAWS.md GL-40).
add_test(
    NAME wave_manifest_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_wave_manifest.py" --selftest
)
set_tests_properties(wave_manifest_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

add_test(
    NAME wave_manifest_piso_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_wave_manifest.py" --piso
)
set_tests_properties(wave_manifest_piso_test PROPERTIES LABELS consume)

# CI-PIN-PKG-C (D-WP1-0014, desenho 1a, parecer do CLO secao 7): o portao de
# correspondencia do artifact cachyos-repo-onda (origem cachyos, fonte exato,
# licenca, manifesto e a ressalva GPL) e a trava que impede qualquer passo do CI
# de republicar os pacotes do Arch. O autoteste roda em todo sistema (fixtures
# de texto); o teste real le o ci.yml da arvore. A conferencia real do tar roda
# no contenedor do gerador (GODS_LAWS.md GL-40: piso e sabotagem nos dois sentidos).
add_test(
    NAME cachyos_onda_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_cachyos_onda.py" --selftest
)
set_tests_properties(cachyos_onda_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

add_test(
    NAME cachyos_nao_republica_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_cachyos_nao_republica.py" --selftest
)
set_tests_properties(cachyos_nao_republica_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CI-IMAGEM-ARCH: the Arch source resolver. The selftest replaces git, makepkg and gpg with
# Python doubles, so it runs on every system; its real gpg trust control is
# --selftest-gpg, run by ci-imagem-arch.yml inside the image.
add_test(
    NAME resolve_fontes_arch_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tools/ci/imagem/arch/resolve_fontes.py" --selftest
)
set_tests_properties(resolve_fontes_arch_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

add_test(
    NAME cachyos_nao_republica_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_cachyos_nao_republica.py"
)
set_tests_properties(cachyos_nao_republica_test PROPERTIES LABELS consume)

# W9-C CI-ROBUSTEZ (GODS_LAWS.md GL-20): repeticao de 3 tentativas dos downloads
# do cachyos.sh. Teste de shell puro, sem Docker, sem rede (comandos falsos).
if(UNIX)
    add_test(
        NAME cachyos_retentativas_test
        COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_cachyos_retentativas.sh"
    )
    set_tests_properties(cachyos_retentativas_test PROPERTIES LABELS consume)
endif()

# CI-PIN-PKG-B (D-W8-2090, ordem do CTO, item 3): a UNIAO dos pacotes Fedora sai dos proprios pontos de instalacao
# (tools/ci/env/fedora.sh, ci.yml, Containerfile). O autoteste roda em todo sistema (texto puro); o teste real le o
# repositorio e reprova se algum ponto sumir ou vier vazio (GODS_LAWS.md GL-40: varredura vazia nunca e verde).
add_test(
    NAME fedora_lock_union_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tools/ci/env/lock/uniao_fedora.py" --selftest
)
set_tests_properties(fedora_lock_union_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

add_test(
    NAME fedora_lock_union_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tools/ci/env/lock/uniao_fedora.py"
)
set_tests_properties(fedora_lock_union_test PROPERTIES LABELS consume)

# CI-PIN-PKG-C (tools/ci/env/lock/fonte_git.sh): autoteste POSIX sh com fixture local (git init + tags, sem rede).
# Registrado em if(UNIX) pela mesma forma de visibility_selftest e port_privacy_selftest: o unico chamador
# (gerar_cachyos_repo.sh) e' gerador POSIX que so roda no job Linux. No Windows o autoteste nao roda, e essa
# exclusao esta declarada aqui, nao silenciosa.
if(UNIX)
    add_test(
        NAME fonte_git_lock_selftest
        COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/../tools/ci/env/lock/fonte_git.sh" --selftest
    )
    set_tests_properties(fonte_git_lock_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# Container fixture INCLUDES gate (06/09/2026, GODS_LAWS.md GL-04/L-17/
# L-36/GL-40, conserto dos dois vermelhos da onda W6b): closes the blind
# spot the whole-tree rewrite of prepare_arch_ports_fixture.sh's own
# copy_source_tree() opens by construction - staging every .hpp/.cpp/.h
# under src/, include/ and tests/parity/ instead of a hand-named list of
# directories means a header can move to a directory nobody taught this
# gate about, and a bare `docker build` would only find out several
# fixtures in, with "No such file or directory". See tests/tools/
# check_container_fixture_includes.py's own header for the full shape.
#
# NO REAL-MODE ctest CASE HERE, unlike container_fixture_inventory_test
# right above (which only ever reads two plain-text files already
# present in any checkout): this gate's real mode needs a STAGED tree,
# which only prepare_arch_ports_fixture.sh's own `sh` script produces -
# that script already calls this gate as its own last step, and
# .github/workflows/ci.yml's own `wayland-container` job already runs
# that script before `docker build`. --selftest here is fully hermetic
# (its own tempfile fixtures, never the real staged tree), so it is
# registered on all five platforms with no guard, same GATE-TREE-PARITY
# shape as container_fixture_inventory_selftest above.
add_test(
    NAME container_fixture_includes_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_container_fixture_includes.py" --selftest
)
set_tests_properties(container_fixture_includes_selftest PROPERTIES LABELS selftest)

# Container fixture LINK gate (08/09/2026, GODS_LAWS.md L-11/L-17/L-36/
# GL-40, quarta mordida de "lista de fontes mantida a mao" - server run
# 34192811273): sibling of container_fixture_includes_selftest above,
# closing the blind spot that gate cannot by construction - it proves
# every #include resolves, never that the resulting TUs LINK. A
# production atom (flush_retry_policy.cpp) started being called from a
# sibling TU (display_adapter.cpp) through a header BOTH already
# #include - no #include ever moved, so the includes gate stayed green
# while sixteen of this Containerfile's own g++ invocations died at
# real `ld` time with "undefined reference". See tests/tools/
# check_container_fixture_link.py's own header comment for the full
# account.
#
# NO REAL-MODE ctest CASE HERE, same reason container_fixture_includes_
# selftest right above has none: real mode RUNS the Containerfile's own
# g++/gcc invocations against a STAGED tree that only prepare_arch_
# ports_fixture.sh's own `sh` script produces - that script already
# calls this gate as the LAST step of its own main(), right after
# verify_fixture_includes(), and .github/workflows/ci.yml's own
# `wayland-container` job already runs that script before `docker
# build`. --selftest here is fully hermetic (its own tempfile fixtures,
# a synthetic two-file "atom skipped from the link" case that never
# touches Wayland/EGL, so it needs none of this host's dev packages -
# see that script's own selftest_missing_atom_reproves() for the exact
# shape), so it is registered on all five platforms with no guard, same
# GATE-TREE-PARITY shape as container_fixture_includes_selftest.
#
# CONSERTO 08/09/2026 (server run 34215308251, GODS_LAWS.md L-17/L-36/
# L-49): "hermetic" above was true for the Wayland/EGL dev packages,
# but the synthetic fixture still shelled out to a LITERAL "g++" -
# that's an environment fact this gate's own author congealed by
# accident, and it reproved on 8 of the matrix's 22 legs the moment
# g++ was not literally spelled that way (Ubuntu installs the
# versioned "g++-14" on purpose, no bare "g++" exists) or the temp
# path it built used backslashes (Windows). check_container_fixture_
# link.py's own discover_selftest_compiler() now finds a real GNU-
# compatible compiler instead of assuming the name - CMAKE_CXX_
# COMPILER/CMAKE_CXX_COMPILER_ID passed below are the FIRST source it
# tries (same "already proven to work by this very build" reasoning
# as the CMAKE_CXX_COMPILER/CMAKE_CXX_COMPILER_ID pair threaded to
# other python gates elsewhere in this file), with a PATH search as
# fallback and a DECLARED, counted skip (CTest's own SKIP_RETURN_CODE,
# never a silent pass) when neither source finds one - see that
# function's own comment for why CMAKE_CXX_COMPILER is rejected
# outright when its ID is MSVC (Windows CI's own CXX compiler for the
# PRODUCT build, incompatible with this fixture's GNU-flavored flags).
# glintfx-nested-build: heavy - o --selftest roda o compilador e o ligador REAIS por controle (MinGW g++ e ld no Windows, onde criar processo e ligar sao caros e sensiveis ao hospedeiro): 0,52 s no Linux e 12,9 a 63,0 s em 7 runs no Windows (CI 36745583418 e anteriores, errata sec. 26); trinco PROVISORIO, vira `PROCESSORS n` medido; o proprio --selftest imprime o tempo de CADA controle
add_test(
    NAME container_fixture_link_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_container_fixture_link.py" --selftest
        "${CMAKE_CXX_COMPILER}" "${CMAKE_CXX_COMPILER_ID}"
)
set_tests_properties(container_fixture_link_selftest PROPERTIES LABELS selftest RESOURCE_LOCK glintfx_nested_build)
set_tests_properties(container_fixture_link_selftest PROPERTIES SKIP_RETURN_CODE 77)

# WL-ACK-CONFIGURE-SEGUINTES: the judge of the WAYLAND_DEBUG trace the wayland-container job reads (ci.yml). Its
# --selftest reads synthetic traces of its own and starts nothing, so it runs on every system.
add_test(
    NAME configure_ack_trace_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_configure_ack_trace.py" --selftest
)
set_tests_properties(configure_ack_trace_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# CONTAINER-LOG-SIGNAL-FIRST (TODO.md, GODS_LAWS.md GL-40/L-45/L-49,
# /var/tmp/glintfx-plan/cauda-w6b.md sec. 4.1): tests/container/
# exec_fixture.sh e' o atomo que os 18 passos `docker exec ... | tee
# -a` do job `wayland-container` (.github/workflows/ci.yml) passam a
# usar (meca com `grep -c "tests/container/exec_fixture.sh
# glintfx-wltest-clean" .github/workflows/ci.yml`, descontando o
# controle negativo cn5, que usa o mesmo atomo mas nao e' passo de
# fixture) - imprime o veredito (fixture, codigo de saida, NOME do sinal
# quando >=128, tamanho da saida) ANTES de qualquer byte da saida
# capturada, para que uma fixture morta por sinal nao esconda o
# veredito atras do ruido do driver. --selftest exercita os quatro
# controles (sucesso limpo, morte por sinal, reprovacao comum, piso
# de varredura vazia de GODS_LAWS.md GL-40) via `--runner "sh -c"` -
# uma substituicao do `docker exec` real que so' o --selftest usa,
# entao roda por completo sem Docker.
#
# GATE-SELFTEST-ORFAO (tests/tools/check_selftest_orphan.py): este
# script declara "--selftest" no proprio dispatcher de argumentos, e
# so' escapa da reprovacao daquele portao por estar registrado aqui -
# nascer sem este bloco o tornaria orfao no mesmo commit.
#
# if(UNIX): o script e' POSIX sh (`#!/usr/bin/env sh`) e usa `kill -l`,
# `mktemp`, `sh -c` como runner alternativo - nenhum existe nativamente
# no Windows CI deste projeto (sem WSL/MSYS na matriz). O job
# `wayland-container` que de fato EXECUTA este atomo em modo real so'
# roda em `ubuntu-latest` de qualquer forma (.github/workflows/ci.yml);
# mesmo GATE-TREE-PARITY downgrade que layers_test/port_privacy_test
# ja documentam para os proprios scripts sh deste diretorio.
if(UNIX)
    add_test(
        NAME container_exec_fixture_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/container/exec_fixture.sh" --selftest
    )
    # TEST-CRASH-QUIET (13/10/2026): os controles de sinal do selftest morrem
    # por tests/tools/die_quietly.py, NAO-DUMPABLE, rodado por este python3;
    # sem a variavel, o selftest recusa em vez de presumir um interpretador.
    set_tests_properties(container_exec_fixture_selftest PROPERTIES LABELS "selftest;ferramenta_ci"
        ENVIRONMENT "GLINTFX_PYTHON3=${GLINTFX_PYTHON3_EXECUTABLE}")

    # HOST-ALERT-GATE (13/10/2026, GODS_LAWS.md GL-09 e L-50): teste nenhum
    # chega a mesa do lider. O selftest prova o vermelho e o verde do portao SO
    # sobre registros de exemplo do diario e, desde o redesenho de 14/10/2026,
    # roda a medicao inteira contra um hospedeiro de mentira (nao acende alerta
    # nenhum). O teste ao vivo sobe um conteiner da casa e roda o
    # exec_fixture.sh --selftest no hospedeiro, e reprova se aparecer AVC com a
    # categoria MCS daquele conteiner ou core dump do escopo proprio do teste ou
    # do conteiner. Sai 77 (pulo DECLARADO, "Skipped" no ctest) SO onde alerta
    # nenhum nosso e mensuravel: SELinux desligado (nem enforcing nem permissive)
    # ou sem o CLI do docker, e o core dump fora de alcance (kernel.core_pattern
    # sem systemd-coredump, ou o teste dentro de um conteiner, fora do namespace
    # de PID inicial, como nos jobs Linux do CI: o core dump vai ao diario do
    # hospedeiro, que dali nao se le). Onde um alerta e mensuravel e falta o que
    # o mede (a imagem da casa, o diario legivel por conteudo antes, durante e
    # depois da janela, o escopo do systemd-run, o logger), REPROVA: fonte
    # ausente nunca passa, e programa ausente e fonte ausente, sem traceback
    # (alertas-fix1, alertas-fix2 e redesenho; a regra 77 contra 99 do Automake
    # e do Meson).
    add_test(
        NAME host_alert_gate_selftest
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_host_alerts_selftest.py" --selftest
    )
    set_tests_properties(host_alert_gate_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    add_test(
        NAME host_alert_gate_test
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}" -I
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_host_alerts.py" --live
            "${PROJECT_SOURCE_DIR}" "${GLINTFX_PYTHON3_EXECUTABLE}"
    )
    set_tests_properties(host_alert_gate_test PROPERTIES LABELS host
        SKIP_RETURN_CODE 77 RUN_SERIAL TRUE TIMEOUT 300)
endif()

# CONTAINER-LEAK-COUNTER sub-fatia S3 (/var/tmp/glintfx-plan/leak-
# counter.md sec. 5, GODS_LAWS.md L-36/GL-40): check_alloc_report.sh e
# QUEM APLICA O CRITERIO que o gancho de S2 (tests/container/alloc_
# counter_hook.cpp) so mede e relata - o job `wayland-container`
# (.github/workflows/ci.yml) chama este script em modo real, nas duas
# pernas, depois das dezoito fixtures rodarem. --selftest prova a
# logica de criterio (seis controles: positivo, vazamento, fixture sem
# contador, piso de varredura, estouro da tabela de blocos vivos, e
# inventario vazio) sem Docker nenhum - mesmo idioma de container_exec_
# fixture_selftest logo acima.
#
# if(UNIX): mesmo motivo de container_exec_fixture_selftest - POSIX sh
# (`#!/usr/bin/env sh`) com `mktemp`/`awk` plain POSIX, e o job real
# que EXECUTA este atomo contra Docker so roda em `ubuntu-latest`
# de qualquer forma. GATE-SELFTEST-ORFAO (tests/tools/check_selftest_
# orphan.py): este registro e o que evita este script nascer orfao no
# mesmo commit (o dispatcher `--selftest` dele e o padrao que aquele
# gate procura).
if(UNIX)
    add_test(
        NAME container_alloc_report_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/container/check_alloc_report.sh" --selftest
    )
    set_tests_properties(container_alloc_report_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# CONT-WARMUP (TODO.md, GODS_LAWS.md L-35/L-36/GL-40): run_compositor.sh's
# own wait_for_compositor_ready() used to prove only that a process
# named kwin_wayland EXISTS (`pgrep -x kwin_wayland`), never that it
# already ACCEPTS a connection - measured live, 06/09/2026 (the first
# real connection attempt failed with a platform error; later ones
# passed seconds after, with the process already long visible to
# pgrep). --selftest proves the fixed loop with cases (a probe that
# never accepts must reprove within budget; a probe that accepts only
# after a fixed number of tries must be WAITED for, never declared
# ready early) - both hermetic, no Docker/kwin_wayland involved, same
# idiom container_exec_fixture_selftest/container_alloc_report_selftest
# above already use.
#
# if(UNIX): mesmo motivo dos dois blocos acima - POSIX sh
# (`#!/usr/bin/env sh`), e o job real que sobe este script como
# ENTRYPOINT contra Docker so roda em `ubuntu-latest` de qualquer
# forma. GATE-SELFTEST-ORFAO (tests/tools/check_selftest_orphan.py):
# este registro e o que evita run_compositor.sh nascer orfao no mesmo
# commit (o dispatcher `--selftest` dele e o padrao que aquele gate
# procura).
if(UNIX)
    add_test(
        NAME container_run_compositor_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/container/run_compositor.sh" --selftest
    )
    set_tests_properties(container_run_compositor_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# WL-ACK-SMOKE-BLUNT A3e, passo 2 (achado do team-lead, 24/09/2026):
# wait_for_ready_marker.sh substitui a sonda externa que .github/
# workflows/ci.yml's own "Sobe o compositor limpo" usava, sem nenhuma
# sincronia com a verificacao interna do proprio entrypoint (ver o
# cabecalho do proprio script). Mesmo idioma hermetico de --selftest
# que container_run_compositor_selftest acima ja usa (marker_probe()
# redefinida dentro da subshell, sem Docker nenhum) - GATE-SELFTEST-
# ORFAO (tests/tools/check_selftest_orphan.py) e' o que evita este
# script nascer orfao no mesmo commit.
if(UNIX)
    add_test(
        NAME container_wait_for_ready_marker_selftest
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/container/wait_for_ready_marker.sh" --selftest
    )
    set_tests_properties(container_wait_for_ready_marker_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# WIN-CROSS-STAGE, GATE-WIN32-TEST-LINK selftest orfao (achado do
# revisor adversarial NOVO em 10/09/2026, segunda reprovacao da mesma
# fatia): check_win32_test_link.py's own selftest_main() prova, entre
# outras coisas, que classify_link_result() (o conserto de `be93c13`
# para o achado da PRIMEIRA reprovacao - erro de compilacao real
# classificado como falha de ambiente) continua correto - mas nunca
# rodava em lugar nenhum de forma mecanica: `tools/preci.sh` so chama
# o script em modo `--exec`, nunca `--selftest`, e zero entrada
# aparecia em `ctest -N`. A rede que impede a MESMA reprovacao de
# voltar so funcionava se um humano digitasse o comando (GODS_LAWS.md
# L-36/GL-40, "portao que nunca mordeu" aplicado ao autoteste do
# proprio portao). Mesmo idioma de container_fixture_link_selftest
# logo acima: as tres sub-verificacoes "real-toolchain" desta selftest
# exigem docker + a imagem `glintfx-msvc:latest` (ver DEFAULT_IMAGE no
# proprio script); quando ausentes, selftest_main() declara e CONTA o
# pulo (nunca esconde) e sai com o GATE_SKIP_RETURN_CODE (77) do
# proprio script - por isso SKIP_RETURN_CODE 77 aqui tambem, registrado
# sem guarda de plataforma (roda via docker, nao precisa de toolchain
# Windows no host, mesma forma GATE-TREE-PARITY dos gates acima). Nao
# ha modo `--exec` (real) registrado aqui de proposito: ele COMPILA
# codigo de produto contra o container MSVC e so faz sentido dentro da
# rodada completa do espelho (tools/preci.sh, estagio win32-link) ou do
# job `windows` do CI - nunca em `ctest -N`.
# glintfx-blob: fora - liga alvos win32 contra o cl.exe/link.exe (so' no Windows/container MSVC)
# glintfx-nested-build: heavy - o --selftest procura docker e a imagem MSVC (cria processos) e mediu 92,2 s, mesmo pulado com rc 77, no Windows estatico (4,2 a 5,2 s nos runs verdes); trinco por MEDICAO (run 37515318202, Windows estatico, onde a regua de 40 s do ctest_aggregate.py reprovou; MEASURED_HEAVY em check_ctest_parallel_policy.py), vira `PROCESSORS n` medido
add_test(
    NAME win32_test_link_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_win32_test_link.py" --selftest
)
set_tests_properties(win32_test_link_selftest PROPERTIES LABELS selftest RESOURCE_LOCK glintfx_nested_build)
set_tests_properties(win32_test_link_selftest PROPERTIES SKIP_RETURN_CODE 77)

# Varredura do gemeo (GODS_LAWS.md L-17), feita ao consertar o orfao
# acima: alem de check_win32_test_link.py, mais dois scripts de
# tests/tools/ tem --selftest real (controles proprios, nao decoracao)
# e nao apareciam em NENHUM `grep -c` deste arquivo - o MESMO defeito,
# nao um parecido. Os dois sao hermeticos (tempfile proprio, sem
# docker/toolchain externa), entao nenhum SKIP_RETURN_CODE aqui,
# diferente do bloco win32_test_link_selftest acima.
#
# collect_measured.py: le log MEASURED e agrega (tools/preci.sh chama
# em modo --collect no espelho local; .github/workflows/ci.yml usa a
# mesma agregacao via job de upload de artefato); nunca era chamado
# com --selftest em lugar nenhum.
add_test(
    NAME collect_measured_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/collect_measured.py" --selftest
)
set_tests_properties(collect_measured_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# extract_css_named_colors.py: generates tests/fixtures/css_color_4_
# named_colors.txt from a LOCAL, never-committed copy of the CSS Color
# 4 spec source (GFSS-COLOR-ORACLE, TODO.md, GODS_LAWS.md GL-07/GL-08/
# GL-29) - the SAME shape as collect_measured.py immediately above:
# never called with --selftest anywhere else, its REAL invocation needs
# external input this repository deliberately never commits (the spec
# TEXT itself), so only --selftest is registered here as a ctest case -
# see that script's own header comment for the full pipeline this
# exercises against small, in-memory spec-text fixtures.
add_test(
    NAME extract_css_named_colors_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/extract_css_named_colors.py" --selftest
)
set_tests_properties(extract_css_named_colors_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# check_measured_parity.py: compara as secoes MEASURED Linux x Windows
# (chamado por .github/workflows/ci.yml, passo "check_measured_parity.py
# --compare", nunca por `ctest`); nunca era chamado com --selftest em
# lugar nenhum.
#
# check_plan_scope_diff.py (terceiro candidato desta mesma varredura)
# NAO entra aqui: ja e item de tabela proprio (TODO.md, PLAN-SCOPE-
# COLUMNS), com escopo MAIOR que so registrar o --selftest (o item
# tambem faz o portao crescer para as colunas de prova/par, ver o texto
# da propria linha) e dono/onda ja atribuidos - registrar so' o
# --selftest aqui duplicaria/preempeteria aquele item em vez de fechar
# o mesmo defeito.
add_test(
    NAME check_measured_parity_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_measured_parity.py" --selftest
)
set_tests_properties(check_measured_parity_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# PARITY-LOCAL-MIRROR I2 (TODO.md W7-C, docs/plano-w7c-adendo-
# revalidacao.md SS3.I, GODS_LAWS.md GL-04/L-17/GL-20/GL-40): o gemeo de
# parity_textual_test acima, para o portao de MEASURED em vez do
# portao de ctest. O modo --textual roda so a parte que nao depende de
# nenhuma colheita MEASURED - a forma de tests/measured_exceptions.txt
# e o item de cada excecao por chave contra TODO.md real
# (validate_key_exception_deaths(), reusada sem copiar). Registrado
# SEM guarda de sistema, mesma forma GATE-TREE-PARITY de
# parity_textual_test/check_wave_closure_coherence_test: nenhum dos
# dois arquivos que ele le e especifico de sistema.
add_test(
    NAME measured_parity_textual_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_measured_parity.py" --textual
        "${CMAKE_CURRENT_SOURCE_DIR}/measured_exceptions.txt"
        "${CMAKE_SOURCE_DIR}/TODO.md"
)
set_tests_properties(measured_parity_textual_test PROPERTIES LABELS consume)

# PARITY-GATE, decisao do lider apos o achado desta mesma fatia: dez
# verificacoes do lado Windows (DEPZERO-PARITY-WIN, PORT-PRIVACY-WIN,
# EXPORTS-PARITY-WIN, PRECI-WIN, CI-CONSUME) rodavam soltas como passo
# de shell cru do job `windows` em .github/workflows/ci.yml, invisiveis
# a `ctest -N` - o gate de paridade (tests/tools/check_test_parity.py)
# so enxerga `ctest -N`, entao um par real que so existe fora do ctest
# e, para ele, um par que nao existe. Ordem do lider: registrar como
# teste de verdade, no molde que a onda anterior ja usou para os onze
# gates de arvore (GATE-TREE-PARITY) - com um ganho que passa do
# portao: agora QUALQUER pessoa roda estas dez na propria maquina, nao
# so o servidor.
#
# if(WIN32), nao "sem guarda": ao contrario dos onze gates de arvore
# (texto puro, genuinamente OS-agnostico depois de reescritos em
# python3), estas seis usam mecanismo exclusivo do Windows de verdade
# (dumpbin.exe via PowerShell) - a mesma forma que win32_display_
# connect_test/win32_runner_probe_test ja usam acima neste arquivo.
# find_program(pwsh): "shell: pwsh" ja e a shell declarada em todo
# step do job `windows` que chama estes mesmos scripts hoje
# (.github/workflows/ci.yml) - REQUIRED so dentro do bloco if(WIN32),
# nunca nas outras quatro plataformas, onde pwsh pode nem estar
# instalado e nao faz falta nenhuma.
#
# GLINTFX_CTEST_MODO: as seis chamadas reais (nao as de -SelfTest, que
# nao recebem -Modo) usam a MESMA string "compartilhado"/"estatico"
# que .github/workflows/ci.yml ja passa via matrix.modo - derivada
# aqui de BUILD_SHARED_LIBS (a mesma variavel que decide o modo em
# CMakeLists.txt da raiz) para nao depender de o CI continuar
# passando essa string por fora.
if(WIN32)
    find_program(GLINTFX_PWSH_EXECUTABLE NAMES pwsh REQUIRED)

    if(BUILD_SHARED_LIBS)
        set(GLINTFX_CTEST_MODO "compartilhado")
    else()
        set(GLINTFX_CTEST_MODO "estatico")
    endif()

    # DEPZERO-PARITY-WIN: par de dep_zero_binary_test/dep_zero_binary_
    # selftest (unconditional, acima neste arquivo) - a sub-
    # verificacao (c) (dumpbin /imports aqui, readelf -d no Linux)
    # ganhou nome proprio dos dois lados na mesma fatia que fechou este
    # achado (antes vivia EMBUTIDA dentro do dep_zero_test bundlado, e
    # por isso nao tinha gemeo para apontar). Ver tests/parity_
    # aliases.txt.
    # glintfx-blob: fora - pwsh (PowerShell), so' no Windows
    add_test(
        NAME dep_zero_binary_win_selftest
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-dep-zero-win.ps1" -SelfTest
    )
    set_tests_properties(dep_zero_binary_win_selftest PROPERTIES LABELS selftest)

    # glintfx-build-dir: reads-only - INFERENCIA por leitura de tools/ci/check-dep-zero-win.ps1 (nenhuma escrita); nao medido aqui (Windows)

    add_test(
        NAME dep_zero_binary_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-dep-zero-win.ps1"
            -Modo "${GLINTFX_CTEST_MODO}" -BuildDir "${PROJECT_BINARY_DIR}"
    )
    set_tests_properties(dep_zero_binary_win_test PROPERTIES LABELS consume)

    # PORT-PRIVACY-WIN: par EXATO de port_privacy_test/port_privacy_
    # selftest (if(UNIX) acima, tools/check_port_privacy.sh) - os dois
    # lados tem tanto o caso real quanto o proprio autoteste do script,
    # sob o mesmo par de nomes logicos; ver tests/parity_aliases.txt.
    # glintfx-blob: fora - pwsh (PowerShell), so' no Windows
    add_test(
        NAME port_privacy_win_selftest
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-port-privacy-win.ps1" -SelfTest
    )
    set_tests_properties(port_privacy_win_selftest PROPERTIES LABELS selftest)

    # glintfx-build-dir: reads-only - INFERENCIA por leitura de tools/ci/check-port-privacy-win.ps1 (nenhuma escrita); nao medido aqui (Windows)

    add_test(
        NAME port_privacy_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-port-privacy-win.ps1"
            -Modo "${GLINTFX_CTEST_MODO}" -BuildDir "${PROJECT_BINARY_DIR}"
    )
    set_tests_properties(port_privacy_win_test PROPERTIES LABELS consume)

    # EXPORTS-PARITY-WIN: exports_win_test e par de visibility_test
    # (if(UNIX) AND BUILD_SHARED_LIBS acima, tools/check_exports.sh);
    # exports_win_selftest e par de visibility_selftest, que ganhou
    # --selftest proprio na mesma fatia que fechou este achado
    # (check_exports.sh nunca tinha um, o irmao Windows ja tinha) -
    # ver tests/parity_aliases.txt para os dois pares.
    # glintfx-blob: fora - pwsh (PowerShell), so' no Windows
    add_test(
        NAME exports_win_selftest
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-exports-win.ps1" -SelfTest
    )
    set_tests_properties(exports_win_selftest PROPERTIES LABELS selftest)

    # glintfx-build-dir: reads-only - INFERENCIA por leitura de tools/ci/check-exports-win.ps1 (nenhuma escrita); nao medido aqui (Windows)

    add_test(
        NAME exports_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-exports-win.ps1"
            -Modo "${GLINTFX_CTEST_MODO}" -BuildDir "${PROJECT_BINARY_DIR}"
    )
    set_tests_properties(exports_win_test PROPERTIES LABELS consume)

    # RNG-COMPILED-FN, Windows twins of rng_export_symbols_test and rng_mode_symbols_test (UNIX above).
    # Both legs run them: shared reads glintfx.dll (/exports), static reads glintfx.lib (/linkermember:1).
    # The header-only gate reads the OBJECTS of the header-only build, not the .exe: an executable has
    # no COFF symbol table without /DEBUG. $<TARGET_OBJECTS> lists the objects of an OBJECT library
    # (rng_mode_header_only_obj) and the own objects of the executable (main), so both go in one list
    # file written at generate time; the script reads it and fails on an empty list (GL-40).
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/rng_header_only_objects.txt"
         CONTENT "$<JOIN:$<TARGET_OBJECTS:rng_mode_header_only_obj>,\n>\n$<JOIN:$<TARGET_OBJECTS:rng_header_only_exe>,\n>\n")

    # glintfx-build-dir: reads-only - INFERENCIA por leitura de tools/ci/check-rng-exports-win.ps1 (nenhuma escrita); nao medido aqui (Windows)
    add_test(
        NAME rng_export_symbols_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-rng-exports-win.ps1"
            -Modo "${GLINTFX_CTEST_MODO}" -BuildDir "${PROJECT_BINARY_DIR}"
    )
    set_tests_properties(rng_export_symbols_win_test PROPERTIES LABELS consume)

    # glintfx-build-dir: reads-only - INFERENCIA por leitura de tools/ci/check-rng-exports-win.ps1 sobre os objetos do build (nenhuma escrita); nao medido aqui (Windows)
    add_test(
        NAME rng_mode_symbols_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-rng-exports-win.ps1"
            -HeaderOnly -ObjList "${CMAKE_CURRENT_BINARY_DIR}/rng_header_only_objects.txt"
    )
    set_tests_properties(rng_mode_symbols_win_test PROPERTIES LABELS consume)

    # LIB-NO-UNDEF-WIN: no_undef_glintfx_win_test e par de
    # lib_no_undef_test (if(UNIX) acima, tools/check_no_undef_
    # glintfx.py); no_undef_glintfx_win_selftest e par de lib_no_undef_
    # selftest. tools/ci/check-no-undef-glintfx-win.ps1 ja existia no
    # disco (seu proprio cabecalho documenta o defeito historico,
    # commit 8eb7d73, e os quatro controles de -SelfTest) mas nunca
    # tinha virado ctest nem passo cru do job `windows` - medido antes
    # desta fatia: nem tests/CMakeLists.txt nem .github/workflows/
    # ci.yml chamavam o script em lugar nenhum, apesar do comentario
    # acima (bloco if(UNIX), "Windows counterpart... registered in the
    # windows CI job") e de tests/parity_exceptions.txt descreverem os
    # dois como se ja rodassem cru - as duas descricoes estavam
    # desatualizadas, nao havia razao de desenho para a ausencia. Nomes
    # diferentes dos dois lados (mesma convencao dos outros pares desta
    # secao) - ver tests/parity_aliases.txt para o apelido, e
    # tests/parity_exceptions.txt onde a excecao antiga foi removida na
    # mesma fatia.
    # glintfx-blob: fora - pwsh (PowerShell), so' no Windows
    add_test(
        NAME no_undef_glintfx_win_selftest
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-no-undef-glintfx-win.ps1" -SelfTest
    )
    set_tests_properties(no_undef_glintfx_win_selftest PROPERTIES LABELS selftest)

    # glintfx-build-dir: reads-only - INFERENCIA por leitura de tools/ci/check-no-undef-glintfx-win.ps1 (escreve so' objetos sinteticos em GetTempPath); nao medido aqui (Windows)

    add_test(
        NAME no_undef_glintfx_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-no-undef-glintfx-win.ps1"
            -Modo "${GLINTFX_CTEST_MODO}" -BuildDir "${PROJECT_BINARY_DIR}"
    )
    set_tests_properties(no_undef_glintfx_win_test PROPERTIES LABELS consume)

    # CI-CONSUME (Concluido): par de consume_test (if(UNIX) acima,
    # tools/check_consume.sh) - ver tests/parity_aliases.txt.
    # glintfx-build-dir: escreve (RESOURCE_LOCK glintfx_build_dir) - INFERENCIA por leitura de check-consume.ps1 (`cmake --install $buildDir`, gemeo do consume_test); nao medido aqui
    add_test(
        NAME consume_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-consume.ps1"
            -BuildDir "${PROJECT_BINARY_DIR}"
            -PackageSrcDir "${CMAKE_CURRENT_SOURCE_DIR}/package"
    )
    set_tests_properties(consume_win_test PROPERTIES LABELS "consume;compila_biblioteca" RESOURCE_LOCK glintfx_build_dir)

    # CI-CONSUME (Concluido): par de embed_test (if(UNIX) acima,
    # tools/check_embed.sh) - ver tests/parity_aliases.txt.
    # glintfx-nested-build: heavy - monta um CMake + Ninja/MSVC inteiro num diretorio temporario (75,24 s serial no Windows no run 36202987723; ate 117,05 s no Windows Debug no run 38669031219, com TIMEOUT proprio de 360 s desde EMBED-WIN-TIMEOUT); trinco PROVISORIO, vira `PROCESSORS n` medido na etapa 3 da A5 (gemeo Windows do I1, GL-04)
    add_test(
        NAME embed_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-embed.ps1"
            -GlintfxSourceDir "${PROJECT_SOURCE_DIR}"
            -EmbedSrcDir "${CMAKE_CURRENT_SOURCE_DIR}/embed"
    )
    set_tests_properties(embed_win_test PROPERTIES LABELS "consume;compila_biblioteca;montagem_propria" RESOURCE_LOCK glintfx_nested_build)
    # TIMEOUT override, MEASURED not guessed (EMBED-WIN-TIMEOUT, D-W8-525; the same precedent as
    # public_name_collision_test and pkgconfig_test above, GODS_LAWS.md L-44): this test inherited
    # the SUITE-WIDE 120 s default until it timed out on "Windows - Debug" (run 38659724788,
    # ***Timeout 120.06 sec: a killed process, not a completion time, so it is not used below).
    # Completed times pulled from the server (gh run view --job <id> --log, never estimated):
    # 75.24 s (run 36202987723); 102.27 s Debug (run 38575186902); 109.59 s Debug (run
    # 38543250846); 111.12 s Debug (run 38556511988); 107.71 s Debug, 108.78 s static, 105.49 s
    # shared (run 38665857294); 117.05 s Debug, 107.90 s static, 76.25 s shared (run 38669031219);
    # 76.89 s Debug, 110.13 s static, 110.58 s shared (run 38672501272). Worst completed time:
    # 117.05 s, 98% of the old ceiling. Rule 4 of docs/plano-ci-split-per-os.md 4.8 (the one
    # tests/tools/ctest_p1_compare.py applies): 3 x the worst completed time, rounded UP to a
    # multiple of 30 s, never below the current ceiling: 3 x 117.05 = 351.15 -> 360 s.
    # GODS_LAWS.md L-17, not isolated: over the thirteen runs 38177249612 to 38672501272, every
    # test whose worst completed time reached a third of its own ceiling (the trigger of rule 4
    # itself, the "folga P2" line tests/tools/ctest_aggregate.py prints in every CI leg) got the
    # same rule, each with its own numbers at its own registration: public_name_collision_test,
    # pkgconfig_test, pkgconfig_validate_test, embed_test,
    # install_packager_layout_test, install_includedir_win_test,
    # dep_zero_selftest, claim_citations_test, claim_citations_selftest and examples_pass_test.
    # Where the file already recorded a worse completed time (re-read from that run's log), that
    # one counts.
    set_tests_properties(embed_win_test PROPERTIES TIMEOUT 360)

    # PRECI-WIN (Concluido): par de preci_selftest (if(UNIX) acima) -
    # ver tests/parity_aliases.txt. Custo aceito e declarado: no job
    # `windows` este caso corria PRIMEIRO, logo apos o checkout, antes
    # de qualquer preparo pesado de MSVC/CMake (falha rapida, sem pagar
    # o build) - registrado como ctest ele passa a rodar junto com o
    # resto da suite, no mesmo passo "Testes" de .github/workflows/
    # ci.yml, igual ao preci_selftest do lado Linux ja faz. Perde o
    # "falha rapida antes do build pesado"; ganha a paridade mecanica
    # que esta fatia existe para provar.
    # CI-SPLIT-PER-OS A5 F1: gemeo Windows de fase_sh_selftest (helper de FASE em PowerShell).
    # glintfx-blob: fora - pwsh (PowerShell), so' no Windows
    add_test(
        NAME fase_ps1_selftest
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/fase.ps1" -SelfTest
    )
    set_tests_properties(fase_ps1_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

    # glintfx-blob: fora - pwsh (PowerShell), so' no Windows
    add_test(
        NAME preci_win_selftest
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/preci.ps1" -Selftest
    )
    set_tests_properties(preci_win_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

    # Os quatro abaixo fecham o achado OPOSTO da mesma fatia: quatro
    # testes se(UNIX) sem NENHUM mecanismo Windows, nem ctest nem step
    # cru. Decisao do lider: construir o mecanismo Windows de cada um,
    # lendo o gemeo Linux pelo que ele PROVA, nao pelo que ele faz -
    # tres sao checagem real (mecanismo diferente, cobertura igual);
    # o quarto e uma convencao de empacotamento GNU/Linux que nao
    # existe no MSVC, e por isso e ausencia DECLARADA e CONTADA, nunca
    # um teste que some (GODS_LAWS.md GL-40).
    # glintfx-nested-build: heavy - monta um CMake + Ninja/MSVC inteiro num diretorio temporario (36,25 s serial no Windows, run 36202987723, medido pelo CTO); trinco PROVISORIO, vira `PROCESSORS n` medido na etapa 3 da A5 (gemeo Windows do I1, GL-04)
    add_test(
        NAME install_includedir_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-install-includedir-win.ps1"
            -GlintfxSourceDir "${PROJECT_SOURCE_DIR}"
    )
    set_tests_properties(install_includedir_win_test PROPERTIES LABELS "consume;compila_biblioteca;montagem_propria" RESOURCE_LOCK glintfx_nested_build)
    # TIMEOUT override, MEASURED not guessed (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep
    # are written at embed_win_test): worst completed time 60.11 s ("Windows - Debug", run
    # 38556511988); rule 4: 3 x 60.11 = 180.33 -> 210 s.
    set_tests_properties(install_includedir_win_test PROPERTIES TIMEOUT 210)

    # glintfx-build-dir: escreve (RESOURCE_LOCK glintfx_build_dir) - INFERENCIA por leitura de check-output-name-win.ps1 (`cmake --install $buildDir`, gemeo do output_name_test); nao medido aqui

    add_test(
        NAME output_name_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-output-name-win.ps1"
            -BuildDir "${PROJECT_BINARY_DIR}"
            -ConsumerSrcFile "${CMAKE_CURRENT_SOURCE_DIR}/raw_link/main.cpp"
    )
    set_tests_properties(output_name_win_test PROPERTIES LABELS "consume;compila_biblioteca" RESOURCE_LOCK glintfx_build_dir)

    # Declarado NAO APLICAVEL de proposito (ver o cabecalho do script) -
    # nao recebe argumento nenhum, e nunca reprova nesta maquina.
    add_test(
        NAME install_packager_layout_win_test
        COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File
            "${PROJECT_SOURCE_DIR}/tools/ci/check-install-packager-layout-win.ps1"
    )
    set_tests_properties(install_packager_layout_win_test PROPERTIES LABELS consume)

    # tools/ci/check-pkgconfig-installed.ps1 NAO entra aqui: o unico
    # jeito de chama-lo hoje depende de um valor gerado em TEMPO DE
    # EXECUCAO por um passo anterior do job `windows`
    # (steps.consumo_instalado.outputs.prefix, o prefixo de instalacao
    # escolhido por check-consume.ps1) - nao existe em tempo de
    # configure do CMake, e encaixar isso em ctest pede um mecanismo de
    # ordem/dependencia entre casos (CMake FIXTURES_REQUIRES/
    # FIXTURES_SETUP) que nenhum teste desta arvore usa ainda. Fora de
    # escopo desta fatia - relatado ao orquestrador como um decimo-
    # primeiro caso encontrado, nao um dos dez originais.
endif()

# The nested builds use 3.5 of 4 cores each (27/12/2026, taskset -c 2-5), and two at a time take as long as one after the
# other (83.9 s against 83.6 s): the lock stays, and PROCESSORS keeps ctest from starting more than one test beside them.
foreach(glintfx_nested_test IN ITEMS embed_test install_packager_layout_test
        pkgconfig_test pkgconfig_validate_test
        embed_win_test install_includedir_win_test public_name_collision_test)
    if(TEST ${glintfx_nested_test})
        set_tests_properties(${glintfx_nested_test} PROPERTIES PROCESSORS 3)
    endif()
endforeach()

# WAIT-POINTS gate (INBOX, drenagem 06/09/2026, GODS_LAWS.md L-17/L-36/
# GL-40): "a promessa publica de que o desenho e o bombeamento de
# eventos nunca prendem o aplicativo" foi furada duas vezes por um
# poll() sem teto (72754af consertou o primeiro sitio; display_adapter.
# cpp::flush_with_retry() era o gemeo, vivo ate este commit, porque a
# auditoria anterior olhou so' o ponto ja conhecido em vez de enumerar
# o espaco inteiro). check_wait_points.py varre os quatro adaptadores
# que tocam o sistema operacional (mais o atomo compartilhado que este
# commit extraiu, bounded_output_wait.cpp) atras de toda chamada que
# PODE bloquear, e confere cada sitio contra tests/wait_points.txt (o
# manifesto - ver o cabecalho dele para o formato e a classificacao).
# Registrado SEM guarda de sistema, a MESMA forma de layers_test acima
# (GATE-TREE-PARITY, GODS_LAWS.md GL-04): e' Python puro sobre texto
# fonte, nenhuma compilacao envolvida, entao o comportamento e' o mesmo
# em qualquer plataforma.
add_test(
    NAME check_wait_points_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_wait_points.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(check_wait_points_test PROPERTIES LABELS consume)

# GODS_LAWS.md L-36 (portao so conta provado vermelho): --selftest
# fixture os sete controles (positivo, sitio sem declaracao, manifesto
# podre, varredura vazia, agulha dentro de comentario, agulha removida
# com linha do manifesto orfa, sitio com classes conflitantes) contra fixtures
# descartaveis, nunca contra a arvore real - a mesma separacao
# positivo/negativo/vazio que layers_selftest acima ja estabelece.
add_test(
    NAME check_wait_points_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_wait_points.py" --selftest
)
set_tests_properties(check_wait_points_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# bounded_output_wait_test - o vermelho/verde real (nao so' a leitura
# de texto do gate acima) do atomo que substituiu os dois poll(...,
# -1)/write_deadline duplicados (this file's own header comment on
# check_wait_points_test). Wayland-only (raw AF_UNIX socketpair()/
# fcntl()/poll() POSIX, nenhum tipo Windows), mesma guarda if(UNIX) que
# display_connect_failure_test usa logo acima neste arquivo -
# bounded_output_wait.hpp/.cpp em si nao dependem de wayland-client,
# entao nenhum include adicional alem de src/ e' preciso.
if(UNIX)
    glintfx_add_test(bounded_output_wait_test)
    target_include_directories(bounded_output_wait_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(bounded_output_wait_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
    )
endif()

# flush_retry_policy_test - LOOP-RUN fatia 7, conserto pos-revisao
# (docs/plano-w6b-fatias-6-8.md, D-W6b-57; GODS_LAWS.md GL-20): the red/
# green witness for the policy atom that replaced flush_with_retry()'s
# own fixed 100ms budget and unconditional m_fatal latch (this file's
# own header comment on flush_retry_policy.hpp names the defect). Pure
# data in, pure bool out - same if(UNIX) guard as bounded_output_wait_
# test right above it, because bounded_wait_outcome (the enum this atom
# reads) only exists to serve the Wayland write-wait today; no wayland-
# client, no socket, no wl_display needed for this target itself.
if(UNIX)
    glintfx_add_test(flush_retry_policy_test)
    target_include_directories(flush_retry_policy_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(flush_retry_policy_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/bounded_output_wait.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/flush_retry_policy.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
    )
endif()

# incoming_poll_outcome_test - CONT-WARMUP C-2 (docs/plano-fecho-w7b.md
# D-10; GODS_LAWS.md GL-20): the red/green witness for the READ-side
# twin of flush_retry_policy_test right above - the pure atom display_
# adapter.cpp::wait_for_incoming_data() calls to decide what a
# completed poll() means, proven with synthetic `revents` because the
# real kwin_wayland kill-timing never delivers POLLHUP without POLLIN
# live (see incoming_poll_outcome.hpp's own header comment). Pure data
# in (an int and a short), pure enum out - <poll.h> is POSIX-only, same
# if(UNIX) guard as bounded_output_wait_test/flush_retry_policy_test
# right above.
if(UNIX)
    glintfx_add_test(incoming_poll_outcome_test)
    target_include_directories(incoming_poll_outcome_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(incoming_poll_outcome_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
    )
endif()

# incoming_poll_reaction_test - CONT-WARMUP C-6 (revisao adversarial C-5,
# /var/tmp/glintfx-plan/revisao-cont-warmup-c5.md, achado CRITICO-2;
# GODS_LAWS.md GL-17/GL-20/GL-27): the red/green witness for is_incoming_
# poll_connection_fatal() (src/platform/wayland/incoming_poll_reaction.
# hpp) - the atom that closes the exact gap CRITICO-2 named: the
# decision "is a classify_incoming_poll() outcome a real connection
# failure?" used to live, hand-written, inside EACH of the two read-side
# adapters' own switch cases, with nothing testing it directly. Sources
# both the new atom AND incoming_poll_outcome.cpp (this test's own real-
# kernel cases chain a real ::poll() through classify_incoming_poll()
# before ever reaching the atom under test - same shape as flush_retry_
# policy_test right above needing bounded_output_wait.cpp). Same
# if(UNIX) guard as every other atom test in this block - POSIX-only
# (<poll.h>, socketpair(), pipe()), no wayland-client, no wl_display.
if(UNIX)
    glintfx_add_test(incoming_poll_reaction_test)
    target_include_directories(incoming_poll_reaction_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(incoming_poll_reaction_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_outcome.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/incoming_poll_reaction.cpp"
    )
endif()

# check_wave_closure_coherence_test - GODS_LAWS.md GL-11 (emenda de
# 09/09/2026: toda onda a partir da W5 carrega uma linha propria de
# fechamento, `CI-VERDE-<onda>`). Achado do lider, 09/09/2026: a linha
# de fechamento da W5 estava marcada Concluido com QUATRO itens da
# mesma onda ainda abertos - a onda fechou, ganhou marca de versao e
# rotulo publicados, carregando divida dentro (ver o cabecalho de
# tests/tools/check_wave_closure_coherence.py para o relato completo e
# a estreia vermelha/verde contra os commits reais `b86378b`/`deae7e1`).
# Este portao confronta, para toda linha `CI-VERDE-<onda>` marcada
# concluida, se TODO item da mesma onda (mesmo valor normalizado da
# coluna Onda) tambem esta concluido - reprovando nomeando a onda, a
# linha de fecho e cada item fora de conformidade. Python puro sobre
# texto de TODO.md, nenhuma compilacao envolvida - registrado SEM
# guarda de sistema, a mesma forma GATE-TREE-PARITY (GODS_LAWS.md GL-04)
# de dup_laws_test/round_order_test acima.
add_test(
    NAME check_wave_closure_coherence_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_wave_closure_coherence.py"
        "${CMAKE_SOURCE_DIR}/TODO.md"
)
set_tests_properties(check_wave_closure_coherence_test PROPERTIES LABELS consume)

# GODS_LAWS.md L-36 (portao so conta provado vermelho): --selftest
# fixture os seis controles (conforme, violada - a forma exata do
# achado real -, varredura vazia, celula com pipe escapado, onda sem
# linha de fechamento nao e' violacao, estado fora do vocabulario) contra
# fixtures descartaveis, nunca contra a arvore real.
add_test(
    NAME check_wave_closure_coherence_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_wave_closure_coherence.py" --selftest
)
set_tests_properties(check_wave_closure_coherence_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# GATE-SELFTEST-ORFAO (TODO.md, GODS_LAWS.md L-17/L-36/GL-40): fecha a
# classe de defeito que ja reincidiu QUATRO vezes neste repositorio -
# uma ferramenta com autoteste proprio (--selftest/-SelfTest) que NADA
# MECANICO chama, entao so protege se um humano lembrar de digitar o
# comando (check_win32_test_link.py, achado na segunda reprovacao de
# WIN-CROSS-STAGE; collect_measured.py e check_measured_parity.py,
# achados junto; e tools/win-vm-lab/provar-isolamento.sh, achado na
# terceira reprovacao - o mais grave dos quatro, porque e' o autoteste
# que prova o isolamento da VM Windows contra a sessao de trabalho do
# lider, GODS_LAWS.md GL-09/L-50). A causa raiz (pesquisa obrigatoria na
# terceira volta, GODS_LAWS.md L-22/GL-42): varredura MANUAL por
# diretorio erra de novo por construcao - cada rodada consertou o
# orfao que aquela varredura enxergava (tests/tools/), e a proxima
# tinha o mesmo ponto cego geometrico (provar-isolamento.sh mora em
# tools/win-vm-lab/, fora dali). Este portao varre o REPOSITORIO
# inteiro (git ls-files, tracked+untracked) por padrao de CODIGO -
# nunca nome de arquivo - que o proprio analisador de opcoes de um
# script .py/.sh/.ps1 usa para despachar autoteste, cruza contra
# tests/CMakeLists.txt (este mesmo arquivo, o unico registro de ctest
# do projeto), e reprova nomeando cada orfao - com uma unica excecao
# declarada e impressa (tests/tools/selftest_orphan_exceptions.txt,
# check_plan_scope_diff.py, ja reservado ao item PLAN-SCOPE-COLUMNS).
# Ver o cabecalho de tests/tools/check_selftest_orphan.py para os
# falsos-positivos MEDIDOS na arvore real (zero) e o que este gate
# declaradamente nao pega.
#
# Python puro sobre texto (git ls-files + leitura de arquivo) mais
# `git` no PATH - nada platform-specific, registrado SEM guarda de
# sistema, mesma forma GATE-TREE-PARITY (GODS_LAWS.md GL-04) de
# check_wave_closure_coherence_test logo acima.
add_test(
    NAME check_selftest_orphan_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_selftest_orphan.py" --check
        "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(check_selftest_orphan_test PROPERTIES LABELS "consume;ferramenta_ci")

add_test(
    NAME check_selftest_orphan_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_selftest_orphan.py" --selftest
)
set_tests_properties(check_selftest_orphan_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# SELFTEST-CHECK-CANARY, CANARY-2 (D-W8-357, GODS_LAWS.md L-33, L-36, GL-40): one owner for check(). The
# SELFTEST-CHECK-CANARY, CANARY-3 (D-W8-360 to D-W8-362, GODS_LAWS.md L-17, L-36, GL-40): the EFFECT of check().
# Every module of the repository that names check is imported, and its check, called with a false condition,
# must stop with a non-zero SystemExit. The --selftest is the executor's form, so its line is a site of
# check_no_pass_regex.cmake (the helper's site leaves and this one enters: the count stays 12).
add_test(
    NAME selftest_check_effect_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_selftest_check_effect.py" --check
        "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(selftest_check_effect_test PROPERTIES LABELS consume)

add_test(
    NAME check_selftest_check_effect_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 9 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_selftest_check_effect.py" --selftest
)
set_tests_properties(check_selftest_check_effect_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# check_format_selftest - o autoteste do gate de formato que entrou em
# be66fa6 (item LOOP-FMT-CLASS, cadeia de ganchos do commit) - registro
# que faltava e que check_selftest_orphan_test (logo acima) reprovou
# por ausencia (GATE-SELFTEST-ORFAO pegando o proprio commit que o
# instalou).
#
# CONSERTO (10/09/2026, mesmo item LOOP-FMT-CLASS, achado no run
# 34526530748 / commit a59a297): registrado SEM guarda de ferramenta -
# reprovava em TODO job Linux/Windows da matriz porque nenhum deles
# instala clang-format (medido: `linux`/`windows` rodam a suite
# completa mas so instalam a cadeia de compilacao pura; `lint` instala
# clang-format mas nunca EXECUTA a suite, so lista com `ctest -N` para
# o inventario de paridade - ver o comentario de SELFTEST_SKIP_BANNER
# em tools/check_format.py para os dois casos medidos por extenso).
# check_format.py --selftest agora se auto-pula (GATE_SKIP_RETURN_CODE
# = 77) quando 'clang-format' falta no PATH REAL do processo, e
# SKIP_RETURN_CODE 77 aqui e' o que ensina o CTest a ler esse codigo
# como "Not Run" em vez de falha - a MESMA convencao de
# win_vm_lab_isolamento_selftest logo abaixo neste arquivo. Escolhido
# em vez de registro condicional (o outro precedente da casa,
# preci_selftest): registro condicional faria o teste SUMIR do
# inventario de paridade Linux x Windows em metade da matriz -
# exatamente a assimetria silenciosa que GODS_LAWS.md GL-04 proibe.
# Com SKIP_RETURN_CODE o teste continua LISTADO (ctest -N) em toda
# perna, so nao executa onde a ferramenta falta.
add_test(
    NAME check_format_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_format.py" --selftest
)
set_tests_properties(check_format_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
set_tests_properties(check_format_selftest PROPERTIES SKIP_RETURN_CODE 77)

# O ORFAO REAL que a pesquisa acima nomeia, fechado no mesmo commit
# deste gate: tools/win-vm-lab/provar-isolamento.sh --selftest e'
# hermetico (le tools/win-vm-lab/fixtures/dominio-{sabotado,limpo}.xml
# ja versionadas, nunca toca libvirt/QEMU de verdade), mas depende de
# `xmlstarlet` - ausente das imagens de CI deste projeto (medido:
# `grep -c xmlstarlet .github/workflows/ci.yml` devolve zero), e
# instalar pacote de sistema sem autorizacao e' proibido (GODS_LAWS.md
# L-51). O proprio script ganhou, no mesmo commit, uma guarda
# `command -v xmlstarlet` que sai com o codigo de AUSENCIA DECLARADA
# (77) quando a ferramenta nao esta no PATH - a MESMA convencao que
# win32_test_link_selftest/container_fixture_link_selftest ja usam
# acima neste arquivo (CTest SKIP_RETURN_CODE).
#
# GUARDA DE PLATAFORMA (conserto de 10/09/2026, GODS_LAWS.md GL-04/L-17,
# achado no run 34505397461/commit 32b7044): o comentario anterior dizia
# "registrado SEM guarda de plataforma" e estava ERRADO na pratica - um
# script POSIX sh (`#!/usr/bin/env bash`, sem shebang que o Windows
# reconheca) nao tem interprete nos runners Windows da matriz, e o
# add_test morria com BAD_COMMAND ANTES do proprio script rodar e poder
# decidir o SKIP_RETURN_CODE 77 - a ausencia de xmlstarlet so e' avaliada
# DEPOIS que o processo consegue nascer. Os irmaos de shell da casa
# (visibility_test/check_exports.sh, port_privacy_test/check_port_
# privacy.sh, ambos se if(UNIX) acima neste arquivo) ja seguem esta
# forma; este alvo adota o mesmo idioma. ONDE ELE EFETIVAMENTE RODA:
# so nos quatro alvos Unix da matriz (Fedora, Ubuntu, CachyOS, Arch) -
# nao e' lacuna de protecao, e' a fronteira correta: a VM Windows de
# tools/win-vm-lab/ e' laboratorio libvirt/QEMU, que so existe em host
# Linux; nao ha maquina virtual Windows a isolar quando o proprio
# runner JA E' Windows. GATE-SELFTEST-ORFAO (check_selftest_orphan_test
# acima) continua vendo este add_test dentro do if(UNIX) e nao o marca
# orfao - a guarda de plataforma nao remove o registro, so restringe
# onde ele conta.
if(UNIX)
    add_test(
        NAME win_vm_lab_isolamento_selftest
        COMMAND "${PROJECT_SOURCE_DIR}/tests/tools/armadilha/run_com_armadilha.sh" "${PROJECT_SOURCE_DIR}/tools/win-vm-lab/provar-isolamento.sh" --selftest
    )
    set_tests_properties(win_vm_lab_isolamento_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    set_tests_properties(win_vm_lab_isolamento_selftest PROPERTIES SKIP_RETURN_CODE 77)
endif()

# D-A27 (CI-SPLIT-PER-OS, GL-09/L-50, C-1 do CTO): os seis selftests de tools/win-vm-lab rodam
# SEMPRE por run_com_armadilha.sh: DENTRO de um bwrap (--unshare-all, /var/tmp, /run e /home
# privados, repositorio so' leitura), com o isolamento provado antes, virsh/virt-install/
# qemu-system-*/ssh/scp na frente do PATH (registram e saem 97) e reprovacao se o log nao
# estiver vazio; sem bwrap sai 77 (pulo). Este teste prova que o envoltorio morde; usa so'
# test:///default, dominio falso e discos de 1 MiB dele mesmo.
if(UNIX)
    # glintfx-armadilha: isento - e' o teste DO envoltorio: chama o run_com_armadilha.sh por dentro e so' toca ferramentas de VM em fixtures inofensivas (test:///default, discos de 1 MiB dele)
    add_test(
        NAME armadilha_selftest
        COMMAND "${PROJECT_SOURCE_DIR}/tests/tools/armadilha/armadilha_selftest.sh" --selftest
    )
    set_tests_properties(armadilha_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    set_tests_properties(armadilha_selftest PROPERTIES SKIP_RETURN_CODE 77)
endif()

# WIN-RUNNER-PROPRIO sub-fatia V-1 (GODS_LAWS.md L-35/L-36/GL-40/L-45,
# 22/09/2026): os dois runners que levam um binario ao convidado Windows e
# leem o resultado (tools/win-vm-lab/rodar-caminho.sh, por caminho completo;
# rodar-um.sh, por nome em C:\Users\glintfx\) tinham `set -u` sem `set -e` e
# o ultimo comando sempre um `echo` - o codigo de saida do PROPRIO SCRIPT
# era sempre 0, mesmo com o convidado falhando ou nunca terminando (medido
# com dubles de `virsh`). Cada script agora prova, contra dubles de `virsh`
# (nunca contra libvirt/QEMU real), os quatro sinais distintos que o
# convidado pode produzir: sucesso (0), guest terminou com erro (3), estouro
# de prazo (124, mesma convencao do `timeout(1)` do GNU coreutils) e falha
# ao iniciar o processo (1) - MESMA forma de GATE-SELFTEST-ORFAO/registro
# hermetico que win_vm_lab_isolamento_selftest logo acima ja usa nesta
# mesma pasta, e MESMA guarda de plataforma (Unix-only: os dois scripts sao
# bash, sem interprete nos runners Windows da matriz) e MESMO
# SKIP_RETURN_CODE 77 para `jq` ausente (a mesma convencao que
# win_vm_lab_isolamento_selftest ja usa para `xmlstarlet`).
#
# MEDIDO, nao a mencao no arquivo (achado do team-lead, 22/09/2026:
# contar "jq" no texto de ci.yml mede MENCAO, nao INSTALACAO): nenhuma
# linha de instalacao de pacote (`dnf install`/`apt-get install`/
# `pacman -S`) cita jq, e a imagem REAL do alvo primario ja em cache
# local confirma por execucao - `docker run --rm fedora:latest sh -c
# "command -v jq"` nao acha nada. NAO MEDIDO: as imagens de Ubuntu/
# CachyOS/Arch. SKIP_RETURN_CODE 77 acima faz o CTest ler esse codigo
# como "Not Run" (pulo), nunca como falha - a mesma leitura que
# check_format_selftest ja usa mais acima neste arquivo.
if(UNIX)
    add_test(
        NAME win_vm_lab_rodar_caminho_selftest
        COMMAND "${PROJECT_SOURCE_DIR}/tests/tools/armadilha/run_com_armadilha.sh" "${PROJECT_SOURCE_DIR}/tools/win-vm-lab/rodar-caminho.sh" --selftest
    )
    set_tests_properties(win_vm_lab_rodar_caminho_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    set_tests_properties(win_vm_lab_rodar_caminho_selftest PROPERTIES SKIP_RETURN_CODE 77)


    add_test(
        NAME win_vm_lab_rodar_um_selftest
        COMMAND "${PROJECT_SOURCE_DIR}/tests/tools/armadilha/run_com_armadilha.sh" "${PROJECT_SOURCE_DIR}/tools/win-vm-lab/rodar-um.sh" --selftest
    )
    set_tests_properties(win_vm_lab_rodar_um_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    set_tests_properties(win_vm_lab_rodar_um_selftest PROPERTIES SKIP_RETURN_CODE 77)

    # WIN-RUNNER-PROPRIO sub-fatia V-2 (22/09/2026): motorista de sessao
    # (trava + domstate + sobreposicao descartavel + teardown por trap).
    # MESMA forma hermetica dos tres vizinhos acima (registro incondicional
    # dentro de if(UNIX), SKIP_RETURN_CODE 77 para ferramenta ausente -
    # aqui qemu-img/flock, ver a guarda no topo do proprio script).
    add_test(
        NAME win_vm_lab_sessao_selftest
        COMMAND "${PROJECT_SOURCE_DIR}/tests/tools/armadilha/run_com_armadilha.sh" "${PROJECT_SOURCE_DIR}/tools/win-vm-lab/sessao.sh" --selftest
    )
    set_tests_properties(win_vm_lab_sessao_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    set_tests_properties(win_vm_lab_sessao_selftest PROPERTIES SKIP_RETURN_CODE 77)

    # WIN-RUNNER-PROPRIO sub-fatia V-3 (22/09/2026): coletor de resultado por
    # guest-file-read, com md5 conferido nas duas pontas (o hash pedido ao
    # CONVIDADO via certutil -hashfile, contra o hash calculado sobre a copia
    # local depois da reconstrucao) e piso de varredura nao-vazia (GL-40) -
    # pedir a coleta de um diretorio sem arquivo nenhum e' recusa, nunca
    # sucesso silencioso. MESMA forma hermetica dos quatro vizinhos acima
    # (duble de virsh, nunca libvirt/QEMU real; SKIP_RETURN_CODE 77 para
    # ferramenta ausente - aqui jq/md5sum/base64/dd/stat, ver a guarda no
    # topo do proprio script).
    add_test(
        NAME win_vm_lab_coletar_resultados_selftest
        COMMAND "${PROJECT_SOURCE_DIR}/tests/tools/armadilha/run_com_armadilha.sh" "${PROJECT_SOURCE_DIR}/tools/win-vm-lab/coletar-resultados.sh" --selftest
    )
    set_tests_properties(win_vm_lab_coletar_resultados_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    set_tests_properties(win_vm_lab_coletar_resultados_selftest PROPERTIES SKIP_RETURN_CODE 77)

    # WIN-RUNNER-PROPRIO sub-fatia V-6a (23/09/2026, docs/plano-fecho-w7b.md
    # secao 2.2.2): caminho de CONSOLIDACAO da sobreposicao qcow2 de volta
    # ao disco base (`qemu-img commit`), com tres guardas -- trava de
    # exclusao mutua, maquina confirmada desligada por `virsh domstate`, e
    # copia de seguranca (`cp --reflink=always`) conferida por soma ANTES
    # do commit. NUNCA toca o disco real de 17 GiB: o --selftest roda so'
    # contra um par base/sobreposicao de BRINQUEDO que ele mesmo cria e
    # apaga (a primeira consolidacao REAL e' item separado,
    # `WIN-LAB-INSTALAR`, que exige aval do lider - L-01). MESMA forma
    # hermetica dos cinco vizinhos acima (duble de virsh, nunca libvirt/
    # QEMU real; SKIP_RETURN_CODE 77 para ferramenta ausente - aqui
    # qemu-img/flock/sha256sum/cp, ver a guarda no topo do proprio script).
    add_test(
        NAME win_vm_lab_consolidar_selftest
        COMMAND "${PROJECT_SOURCE_DIR}/tests/tools/armadilha/run_com_armadilha.sh" "${PROJECT_SOURCE_DIR}/tools/win-vm-lab/consolidar.sh" --selftest
    )
    set_tests_properties(win_vm_lab_consolidar_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
    set_tests_properties(win_vm_lab_consolidar_selftest PROPERTIES SKIP_RETURN_CODE 77)
endif()

# Checagem estatica SERIAL em job Windows (GODS_LAWS.md GL-23 item 3,
# ordem do lider 19/09/2026: "Nos proximos runs com Windows, paralelize
# a checagem estatica"). Ja cumprida hoje para o unico passo real
# (`clang-tidy - src/` do job `windows-lint`, paralelizado pelo commit
# 1e950b6 - serial media 43m44s/44m25s/45m22s/34m47s medidos no
# servidor, paralelo mediu 14m10s); este portao existe para que NENHUM
# passo novo, em NENHUM job Windows futuro, volte a chamar clang-tidy/
# cppcheck/clang-format/clang-query um arquivo por vez dentro de um
# laco `foreach (`/`for (`/`ForEach-Object` sem `-Parallel`. Ver
# tests/tools/check_windows_static_parallel.py's own header para a
# classificacao estrutural (pilha de chaves, nunca substring solta) e
# a exclusao de linha de comentario que a prosa deste proprio ci.yml
# exige.
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04): registrado sem guarda de
# sistema, mesma forma que container_kill_order_test/check_no_x11_test
# acima - o script so' le .github/workflows/ci.yml, texto puro, nenhum
# Docker envolvido, roda identico nas cinco plataformas.
add_test(
    NAME check_windows_static_parallel_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_windows_static_parallel.py"
        --check
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(check_windows_static_parallel_test PROPERTIES LABELS consume)

add_test(
    NAME check_windows_static_parallel_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_windows_static_parallel.py"
        --selftest
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(check_windows_static_parallel_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# Teto de tempo por trabalho no CI (TODO.md CI-TIMEOUTS-GATE, GODS_LAWS.md
# GL-04/GL-17/GL-20/GL-23/L-36/GL-40). A fatia CI-TIMEOUTS deu timeout-minutes
# aos 15 trabalhos de .github/workflows/ci.yml, por classe medida contra
# execucoes reais do servidor (ver o bloco de comentario logo abaixo de
# 'jobs:' em ci.yml). Este portao e' o anti-regressao: casa a lista de
# trabalhos do(s) arquivo(s) de workflow nos DOIS SENTIDOS contra uma
# tabela fechada job->classe - trabalho novo sem classe reprova, entrada
# morta na tabela reprova, teto fora do valor da classe reprova.
#
# Recebe o DIRETORIO .github/workflows/ (nunca "ci.yml" por nome) - e'
# assim que ele cobre o arquivo irmao que ainda nao nasceu sem ninguem
# lembrar de atualiza-lo.
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04): registrado sem guarda de sistema,
# mesma forma que check_windows_static_parallel_test acima - texto puro,
# nenhum Docker, roda identico nas cinco plataformas.
add_test(
    NAME check_ci_timeouts_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_timeouts.py"
        --check
        "${CMAKE_SOURCE_DIR}/.github/workflows"
)
set_tests_properties(check_ci_timeouts_test PROPERTIES LABELS consume)

add_test(
    NAME check_ci_timeouts_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_timeouts.py"
        --selftest
        "${CMAKE_SOURCE_DIR}/.github/workflows"
)
set_tests_properties(check_ci_timeouts_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# CI-FEDORA-DNF-RETRY (GODS_LAWS.md GL-04, GL-20, GL-40, 19/12/2026): the Fedora preparation steps retry the dnf
# zchunk metadata error (and only that) up to 3 times. The --check mode is text-only and runs on every OS; the
# --selftest mode runs the real wrapper against stub dnf/sleep binaries, so it is UNIX-only (parity exception).
add_test(
    NAME check_ci_dnf_retry_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_dnf_retry.py"
        --check
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(check_ci_dnf_retry_test PROPERTIES LABELS consume)

if(UNIX)
    add_test(
        NAME check_ci_dnf_retry_selftest
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_dnf_retry.py"
            --selftest
            "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
    )
    set_tests_properties(check_ci_dnf_retry_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# LINT-LISTA-VAZIA (GODS_LAWS.md GL-04, GL-40, 18/12/2026): portao de forma do ci.yml. Prova que um
# job curto produz e publica lint-fora-do-banco-linux.txt, e que o windows-lint depende dele e nao
# do lint do Fedora. So a forma: o artefato real so o servidor prova. Texto puro,
# sem Docker, sem guarda de sistema, mesma forma que check_ci_timeouts_test acima.
add_test(
    NAME check_ci_lista_fora_banco_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_lista_fora_banco.py"
        --check
        "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(check_ci_lista_fora_banco_test PROPERTIES LABELS consume)

add_test(
    NAME check_ci_lista_fora_banco_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ci_lista_fora_banco.py"
        --selftest
)
set_tests_properties(check_ci_lista_fora_banco_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# EFIC-CI-SELETIVO (E3, D-W8-1231; GODS_LAWS.md GL-40 do projeto): autoteste do instrumento
# tools/ci/ci_verde_completo.py. Controles em memoria: nenhum gh, nenhum git, nenhum Docker. Sem
# guarda de sistema, mesma forma que check_ci_timeouts_selftest acima.
add_test(
    NAME ci_verde_completo_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/ci_verde_completo_selftest.py" --selftest
)
set_tests_properties(ci_verde_completo_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# EFIC-CI-SELETIVO (CI-VERDE-COMPLETO-NOME): portao que confere, no ci.yml REAL, que o nome de exibicao
# usado pelo instrumento ci_verde_completo.py existe como `name:` do job `version-tag`. Renomear o job
# reprova aqui, no CI local, e nao so depois do servidor. Texto puro, sem guarda de sistema.
add_test(
    NAME ci_verde_completo_ci_yml_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/ci_verde_completo_selftest.py"
        --ci-yml "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(ci_verde_completo_ci_yml_test PROPERTIES LABELS consume)

# Camadas do CI (GODS_LAWS.md GL-04, emenda de 27/12/2026): autoteste de tools/ci/ci_camadas.py, em memoria, e a
# conferencia do ci.yml real contra a tabela de trabalhos por modo. Texto puro, sem guarda de sistema.
add_test(
    NAME ci_camadas_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/ci_camadas_selftest.py" --selftest
)
set_tests_properties(ci_camadas_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
add_test(
    NAME ci_camadas_ci_yml_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/ci_camadas_selftest.py"
        --ci-yml "${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml"
)
set_tests_properties(ci_camadas_ci_yml_test PROPERTIES LABELS consume)

# Busca de segredo do CI (CI-SEGREDOS-EM-MERGE-SELFTEST, GL-23 portao 4): controles de tools/ci/gitleaks_varredura.py
# com scanner de mentira e git real num repositorio descartavel. Os controles com o gitleaks de verdade
# (--selftest-real) rodam no trabalho `gitleaks` do ci.yml, onde o binario fixado existe. Sem guarda de sistema.
add_test(
    NAME gitleaks_varredura_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/gitleaks_varredura_selftest.py" --selftest
)
set_tests_properties(gitleaks_varredura_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# Reuso da rodada verde no main (GODS_LAWS.md GL-18 e GL-11, emendas de 27/12/2026): autoteste de tools/ci/ci_reuso.py,
# com API falsa e git real num repositorio descartavel. Sem guarda de sistema: exige git no PATH.
add_test(
    NAME ci_reuso_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/ci_reuso_selftest.py" --selftest
)
set_tests_properties(ci_reuso_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# EFIC-CI-SELETIVO (E3, Ordem B, decisao D2 do CTO): autoteste de tools/ci/conferir_lista.py. Os JSON
# de inventario, universo e selecao saem do ctest real de um projeto descartavel em TMPDIR. Sem guarda
# de sistema: exige cmake e ctest no PATH, e reprova sem eles (sem pulo para isso).
#
# GERADOR (defeito do CI do Arch, rodada 45936134734): o cmake aninhado nao herda o gerador deste build;
# sem -G cai em "Unix Makefiles", e a imagem do Arch nao tem `make`. ENVIRONMENT passa o mesmo gerador
# desta construcao (CMAKE_GENERATOR), e o autoteste usa Ninja se essa variavel faltar. Sem gerador
# nenhum, o autoteste sai com 77: SKIP_RETURN_CODE, pulo declarado e contado pelo agregado.
# Pesado? Nao: fora do top-25 do Windows (piso 5,01 s), sem propriedade de pesado.
add_test(
    NAME conferir_lista_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/conferir_lista_selftest.py" --selftest
)
set_tests_properties(conferir_lista_selftest PROPERTIES LABELS "selftest;ferramenta_ci" ENVIRONMENT "CMAKE_GENERATOR=${CMAKE_GENERATOR}" SKIP_RETURN_CODE 77)

# LAYERS-ORACLE-REPORT sub-fatia J2 (docs/plano-w7c-adendo-revalidacao.md
# secao 3.J, achado N9, decisao D-A11, 24/09/2026): nenhum portao Python
# registrado neste arquivo rodava sem buffer - sob ctest, stdout de
# Python vira "block-buffered" (documentado em sys.stdout da stdlib),
# entao a saida de erro (line-buffered) de um portao aparece ANTES da
# saida normal dele no mesmo log. check_python_unbuffered.py confere que
# TODO teste registrado (ctest --show-only=json-v1, GODS_LAWS.md L-45)
# carrega PYTHONUNBUFFERED=1 no ENVIRONMENT - o conserto em si e' o
# bloco no FIM deste arquivo (depois do ultimo add_test), que aplica a
# variavel a TODO teste do diretorio via a propriedade TESTS, nao so'
# aos que "parecem" chamar Python (ver o cabecalho do script para o
# mutante que isso mata).
# glintfx-build-dir: reads-only - so' roda `ctest --show-only=json-v1` sobre o build dir (snapshot antes/depois: 0 alteracoes, 29/09/2026)
add_test(
    NAME python_unbuffered_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_python_unbuffered.py"
        --compare "${CMAKE_BINARY_DIR}"
)
set_tests_properties(python_unbuffered_test PROPERTIES LABELS consume)

add_test(
    NAME python_unbuffered_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_python_unbuffered.py"
        --selftest
)
set_tests_properties(python_unbuffered_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# QA-SCREEN-CAPTURE P2 (D-W8-20, D-W8-32, D-W8-33): the reader of the
# wire relay's frame captures. raw_to_png.py turns conn<N>_surface<S>.raw
# plus .meta into PNG with an md5 per image and REJECTS zero images
# (CAPTURE-ZERO-FRAME-VERDICT); image_probe.py checks pixel probes on a
# PNG and rejects zero probes. Each one's --selftest runs the three GL-40
# controls (good passes, bad rejects, empty rejects). Standard library
# only (GL-07). The consumer is P3 (capture_known_color_smoke).
# Each selftest below is checked by tests/tools/expect_exit_and_line.cmake (D-W8-114, GODS_LAWS.md
# L-36/GL-40): its exit code must be 0 AND its "N controles OK" line must appear exactly once, with N the
# exact control count. A main that never runs prints no line and fails; a selftest that prints the line
# and then exits 1 also fails. The count is exact, so dropping one control is a visible failure.
add_test(
    NAME raw_to_png_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 44 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/raw_to_png.py" --selftest
)
set_tests_properties(raw_to_png_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

add_test(
    NAME image_probe_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 26 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/image_probe.py" --selftest
)
set_tests_properties(image_probe_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# QA-COMPOSED-PATH G2 (plano-fechamento-w8-r2.md sec. 5.4, D-W8-254/267): composed_photo_facts.py judges one
# composed photo taken by tests/container/composed_photo.sh: which card composed (OpenGL, the expected maker,
# never llvmpipe or softpipe; OpenGL ES too since KWin 6.8, G3-ES) and what ScreenShot2 handed over (QImage
# format 6, 4 or 18, mapped to wl_shm; 18 with R and B swapped). The
# selftest is the criterion table written before the data (L-43); the count is exact, so a dropped control fails.
# G2-fix1: the capture must also be the expected size (640x480 for the demo, D-W8-72) at scale 1.
add_test(
    NAME composed_photo_facts_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 40 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/composed_photo_facts.py" --selftest
)
set_tests_properties(composed_photo_facts_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# QA-COMPOSED-PHOTOS G4a: nvidia_cdi_mounts.py turns the CDI specification that matches the loaded NVIDIA driver
# into the read-only binds of the GeForce photo container (tests/container/composed_photo.sh, card nvidia). The
# selftest reads a hand-written specification with a fake driver version; the count is exact, so a dropped
# control fails.
add_test(
    NAME nvidia_cdi_mounts_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 18 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/nvidia_cdi_mounts.py" --selftest
)
set_tests_properties(nvidia_cdi_mounts_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# QA-SCREEN-CAPTURE P3 (D-W8-33): capture_vs_readback.py compares the relay's
# capture of a frame against the client's own glReadPixels of the same frame,
# pixel by pixel, alpha included. Its --selftest runs on a 2x2 image
# asymmetric in both axes and in every channel (a missing flip or a missing
# R/B swap changes a byte), plus the GL-40 controls (equal passes, one byte
# rejects, empty/ambiguous capture rejects) and the real process exit codes.
# The consumer is tests/container/run_capture_known_color.sh.
add_test(
    NAME capture_vs_readback_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 23 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/capture_vs_readback.py" --selftest
)
set_tests_properties(capture_vs_readback_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# QA-SCREEN-CAPTURE C2b-3 (D-W8-36, D-W8-39): the DRIVER of the Windows capture proof
# (tests/tools/run_capture_known_color_win32.py), the Python counterpart of the container's
# run_capture_known_color.sh. Its --selftest needs no Windows, no tool and no window: a tool double
# writes the capture files, the REAL helpers (raw_to_png.py, capture_vs_readback.py, image_probe.py)
# judge them, and the wiring (modes exactly {off, on}, one pair per mechanism, the alpha-absent flag,
# the probes over the internal reading) is proven with run() doubles. Python, so it runs on every
# system (the sh driver's selftest above is UNIX-only). The executor requires exit 0 and the exact line
# with the control count: dropping a control is a visible change, never a silent one. The real run is registered with the fixture
# (C2b-4); this is only the selftest.
# glintfx-nested-build: heavy - o --selftest roda filhos aninhados (o pinado e o forjador, cada um re-executa o selftest inteiro) e mediu 49,7 s no Windows compartilhado (run 50574721810, 20/12/2026), acima da regua de 40 s do ctest_aggregate.py; trinco por medicao, como os demais pesados deste arquivo.
add_test(
    NAME run_capture_known_color_win32_selftest
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
        "-DEXPECT_LINE=selftest: 129 controles OK"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_capture_known_color_win32.py" --selftest
)
# FAIL_REGULAR_EXPRESSION: a MEASURED or SCANCOUNT line in the selftest output fails it. The value and its rule
# (anything but a letter, a digit or '_' after the word) live in tests/tools/measured_leak_filter.cmake (D-W8-200).
set_tests_properties(run_capture_known_color_win32_selftest PROPERTIES LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "${GLINTFX_MEASURED_LEAK_FILTER}")
# glintfx-nested-build trinco (CI-SELFTEST-DRIVER-TRINCO): chamada separada, a forma da linha LABELS acima e' guardada pelo measured_leak_filter.cmake.
set_tests_properties(run_capture_known_color_win32_selftest PROPERTIES RESOURCE_LOCK glintfx_nested_build)

# QA-SCREEN-CAPTURE P3, revision of the adversarial review: the pure decisions of
# the driver tests/container/run_capture_known_color.sh (stale output directory
# is removed, the mode set is exactly {off, on}, the wait names the presenting
# connection, a timed-out wait says what it expected) and the wiring of one_mode, with its collaborators stubbed (the
# five call mutants of QA-SCREEN-CAPTURE R4-A, DEMO-1 D2a, CAPTURE-DRIVER-WIRING-UNTESTED). No container, no docker:
# only the shell. The executor below requires exit 0 and the exact line with the control count:
# dropping a control is a visible change, never a silent one.
# if(UNIX): the driver is POSIX sh and its selftest uses mktemp; neither exists natively on the Windows CI
# (same reason as container_exec_fixture_selftest above). The Windows side is declared in parity_exceptions.txt.
if(UNIX)
    add_test(
        NAME run_capture_known_color_selftest
        COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
            "-DEXPECT_LINE=selftest: 34 controles OK"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
            sh "${CMAKE_CURRENT_SOURCE_DIR}/container/run_capture_known_color.sh" --selftest
    )
    set_tests_properties(run_capture_known_color_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# QA-COMPOSED-PATH G1a (D-W8-274): the controls of the HostConfig normalization that check_isolation.sh uses
# (hostconfig_json.sh), loaded by the driver's own --selftest (check_isolation_selftest.sh). No container, no docker,
# no socket: every input is text derived from hostconfig_baseline.txt, and the gold hashes were measured before the
# split. The executor requires exit 0 and the exact line with the control count. if(UNIX): POSIX sh, md5sum and
# mktemp do not exist natively on the Windows CI (same reason as run_capture_known_color_selftest above).
if(UNIX)
    add_test(
        NAME check_isolation_selftest
        COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
            "-DEXPECT_LINE=selftest: 54 controles OK"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
            sh "${CMAKE_CURRENT_SOURCE_DIR}/container/check_isolation.sh" --selftest
    )
    set_tests_properties(check_isolation_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# QA-COMPOSED-PHOTOS G4a-fix1: the controls of composed_photo.sh's choice of card, the guards that run BEFORE any
# docker call (the node by vendor and driver, the node the GeForce baseline names, label=disable only on nvidia),
# loaded by the driver's own --selftest (composed_photo_selftest.sh). Fake /sys trees under mktemp; no container,
# no device. The executor requires exit 0 and the exact line with the control count. if(UNIX): POSIX sh and
# mktemp, same reason as check_isolation_selftest above.
if(UNIX)
    add_test(
        NAME composed_photo_selftest
        COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
            "-DEXPECT_LINE=selftest: 9 controles OK"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
            sh "${CMAKE_CURRENT_SOURCE_DIR}/container/composed_photo.sh" --selftest
    )
    set_tests_properties(composed_photo_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# KWIN-68-SEM-PLACA: the controls of the text judges of tests/container/check_image_freshness.sh (the stamp of the
# dnf layer, the Fedora release against the registry's, the kwin package, the verdict), loaded by the driver's --selftest
# (check_image_freshness_selftest.sh). No docker, no network, no image: every input is text. The executor requires
# exit 0 and the exact line with the control count. if(UNIX): POSIX sh, same reason as check_isolation_selftest.
if(UNIX)
    add_test(
        NAME check_image_freshness_selftest
        COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
            "-DEXPECT_LINE=selftest: 26 controles OK"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
            sh "${CMAKE_CURRENT_SOURCE_DIR}/container/check_image_freshness.sh" --selftest
    )
    set_tests_properties(check_image_freshness_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# DEMO-1 D3 (D-W8-74, D-W8-81, D-W8-138): the DRIVER of the Linux capture of one example, first_window, shapes,
# textures or sprite_shadows
# (tests/container/run_example_capture.sh, its table opened by R2D-SHAPES S6, D-W8-1081); its controls live in
# run_example_capture_selftest.sh, loaded by the
# driver's own --selftest. No container and no docker daemon: doubles of docker and of the example on PATH, the REAL
# exec_fixture.sh and timeout, and the REAL raw_to_png.py and image_probe.py. The executor requires exit 0 and the exact
# line. if(UNIX): POSIX sh, mktemp and timeout do not exist on the Windows CI; the Windows side is declared in
# parity_exceptions.txt (the Windows driver of the example is tests/tools/run_example_capture_win32.py, D5b).
if(UNIX)
    add_test(
        NAME run_example_capture_selftest
        COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=0"
            "-DEXPECT_LINE=selftest: 45 controles OK"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
            sh "${CMAKE_CURRENT_SOURCE_DIR}/container/run_example_capture.sh" --selftest
    )
    set_tests_properties(run_example_capture_selftest PROPERTIES LABELS "selftest;ferramenta_ci")
endif()

# DEMO-1 D6-red (D-W8-75, D-W8-127, D-W8-188): the Windows side of the example first_window, the SAME name the
# container inventory gives the Linux capture (check_test_parity.py pairs them by name; arch, cachyos and ubuntu are
# declared in parity_exceptions.txt). The ctest runs the DRIVER (tests/tools/run_example_capture_win32.py): it
# launches the capture tool, which launches the example built by the tree (its options and examples/bin come from
# the glintfx root, cmake/GlintfxExamples.cmake), and judges both captures with the 12 static probes. Executes on the
# CI runner only (a real desktop, GODS_LAWS.md GL-09). The Mesa opengl32 sits beside the example in examples/bin
# (ci.yml). RUN_SERIAL: another window could cover this one and give a false OCLUIDA. TARGET first_window: a tree
# configured with the examples OFF and the tests ON configures on Windows as it does on Linux (GL-04); in the CI the
# parity gate fails if the name is missing.
# WORKING_DIRECTORY is the example's own folder (EXAMPLE-RUN-DIR, D-W8-226): the example runs from where a consumer
# runs it. From tests/, Windows found glintfx.dll in the CURRENT folder (the copy put there for the tests, which the
# DLL search order reaches after the system folders), so the example's own POST_BUILD copy of its runtime DLLs was
# never exercised (the disposable V-12 run 38108577899 survived).
if(WIN32 AND TARGET first_window)
    add_test(
        NAME first_window
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_example_capture_win32.py"
            "$<TARGET_FILE:win32_window_capture>" first_window "$<TARGET_FILE:first_window>"
            "${CMAKE_CURRENT_BINARY_DIR}/first_window_capture_out"
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:first_window>"
    )
    # LABELS unit, not consume (D-W8-60, the same reason as capture_known_color_smoke): the example is built through
    # the root's options, sanitized in the sanitizer job, so the job's `ctest -L '^unit$'` reaches it.
    set_tests_properties(first_window PROPERTIES LABELS unit RUN_SERIAL TRUE TIMEOUT 600)
endif()

# R2D-SHAPES S6 (D-W8-1081, D-W8-1084): the Windows side of the example shapes, registered exactly as first_window
# above (the same driver, the same reasons for every line), judged with its static probes
# (tests/fixtures/shapes_probes.txt, D-W8-1083; the count is the driver's table). The SAME name as the Linux capture
# in the container inventory.
if(WIN32 AND TARGET shapes)
    add_test(
        NAME shapes
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_example_capture_win32.py"
            "$<TARGET_FILE:win32_window_capture>" shapes "$<TARGET_FILE:shapes>"
            "${CMAKE_CURRENT_BINARY_DIR}/shapes_capture_out"
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:shapes>"
    )
    set_tests_properties(shapes PROPERTIES LABELS unit RUN_SERIAL TRUE TIMEOUT 600)
endif()

# The Windows side of the example walk, registered exactly as first_window and shapes above (the same driver, the same
# reasons for every line), judged with its static probes (tests/fixtures/walk_probes.txt; the count is the driver's
# table). The SAME name as the Linux capture in the container inventory. It sits here, after GLINTFX_PYTHON3_EXECUTABLE
# is set by the find_program above, so COMMAND is never empty (the earlier copy at the top of this file ran before it).
if(WIN32 AND TARGET walk)
    add_test(
        NAME walk
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_example_capture_win32.py"
            "$<TARGET_FILE:win32_window_capture>" walk "$<TARGET_FILE:walk>"
            "${CMAKE_CURRENT_BINARY_DIR}/walk_capture_out"
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:walk>"
    )
    set_tests_properties(walk PROPERTIES LABELS unit RUN_SERIAL TRUE TIMEOUT 600)
endif()

# R2D-TEXTURE T7: the Windows side of the example textures, registered exactly as shapes above (the same driver, the
# same reasons for every line), judged with its static probes (tests/fixtures/textures_probes.txt; the count is the
# driver's table). The SAME name as the Linux capture in the container inventory.
if(WIN32 AND TARGET textures)
    add_test(
        NAME textures
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_example_capture_win32.py"
            "$<TARGET_FILE:win32_window_capture>" textures "$<TARGET_FILE:textures>"
            "${CMAKE_CURRENT_BINARY_DIR}/textures_capture_out"
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:textures>"
    )
    set_tests_properties(textures PROPERTIES LABELS unit RUN_SERIAL TRUE TIMEOUT 600)
endif()

# R2D-SPRITE-SHADE H5: the Windows side of the example sprite_shadows, registered exactly as textures above (the same
# driver, the same reasons for every line), judged with its static probes (tests/fixtures/sprite_shadows_probes.txt;
# the count is the driver's table). The SAME name as the Linux capture in the container inventory.
if(WIN32 AND TARGET sprite_shadows)
    add_test(
        NAME sprite_shadows
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_example_capture_win32.py"
            "$<TARGET_FILE:win32_window_capture>" sprite_shadows "$<TARGET_FILE:sprite_shadows>"
            "${CMAKE_CURRENT_BINARY_DIR}/sprite_shadows_capture_out"
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:sprite_shadows>"
    )
    set_tests_properties(sprite_shadows PROPERTIES LABELS unit RUN_SERIAL TRUE TIMEOUT 600)
endif()

# APP-EXAMPLES L3 on Windows: the finished scene, judged after the harness scene-ready line; the same name as the Linux capture.
if(WIN32 AND TARGET loading_screen)
    add_test(
        NAME loading_screen
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_example_capture_win32.py"
            "$<TARGET_FILE:win32_window_capture>" loading_screen "$<TARGET_FILE:loading_screen>"
            "${CMAKE_CURRENT_BINARY_DIR}/loading_screen_capture_out"
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:loading_screen>"
    )
    set_tests_properties(loading_screen PROPERTIES LABELS unit RUN_SERIAL TRUE TIMEOUT 600)
endif()

# APP-EXAMPLES L4b on Windows: the live Escape run of loading_screen (no frame argument, --tap-escape, the exact line with
# quit_by=escape). The same name as the Linux row. Proven only by this test on the Windows CI.
if(WIN32 AND TARGET loading_screen AND TARGET win32_window_capture)
    add_test(
        NAME loading_screen_escape
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_example_capture_win32.py"
            "$<TARGET_FILE:win32_window_capture>" loading_screen_escape "$<TARGET_FILE:loading_screen>"
            "${CMAKE_CURRENT_BINARY_DIR}/loading_screen_escape_capture_out"
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:loading_screen>"
    )
    set_tests_properties(loading_screen_escape PROPERTIES LABELS unit RUN_SERIAL TRUE TIMEOUT 600)
endif()

# APP-EXAMPLES L5 on Windows: the hand-driven loop, judged with its own probes; the same name as the Linux capture.
if(WIN32 AND TARGET manual_loop)
    add_test(
        NAME manual_loop
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_example_capture_win32.py"
            "$<TARGET_FILE:win32_window_capture>" manual_loop "$<TARGET_FILE:manual_loop>"
            "${CMAKE_CURRENT_BINARY_DIR}/manual_loop_capture_out"
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:manual_loop>"
    )
    set_tests_properties(manual_loop PROPERTIES LABELS unit RUN_SERIAL TRUE TIMEOUT 600)
endif()

# QA-SCREEN-CAPTURE C2b-1 (D-W8-36, D-W8-37, D-W8-40; /var/tmp/cto-w8/decisao-c2b.md): the PURE rules of
# the Windows window-capture tool (window count, client area against the virtual screen, the five
# occlusion points and their verdict, the XRGB8888 .meta text). No <windows.h>, no system call: it runs
# on every system, so there is no parity exception.
glintfx_add_test(window_capture_rules_test)
target_include_directories(window_capture_rules_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_sources(window_capture_rules_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/window_capture_rules.cpp")

# QA-SCREEN-CAPTURE D5a (D-W8-113, DEMO-1): the command line of the Windows window-capture tool, as a
# pure unit (the options it accepts, the --ready-line text, the budget ceiling). No <windows.h>, no
# system call: it runs on every system, so there is no parity exception.
glintfx_add_test(window_capture_options_test)
target_include_directories(window_capture_options_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_sources(window_capture_options_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/window_capture_options.cpp")

# QA-SCREEN-CAPTURE C2b-2 (D-W8-36, D-W8-37, D-W8-40): the Windows window-capture tool. It launches the
# fixture itself, finds its window by PID and title (exactly one), reads the pixels by PrintWindow and by
# BitBlt of the screen, and writes one capture pair per mechanism. NOT a test: an executable the driver
# (C2b-3/C2b-4) runs, so no add_test here and no glintfx_add_test (the win32 link gate enumerates those).
# It never shows, hides or activates the FIXTURE'S window (D-W8-37); the only window it shows is its
# own occluder, and only with --sabotage-occlude.
if(WIN32)
    add_executable(win32_window_capture
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/win32_window_capture.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/win32_capture_child.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/win32_capture_grab.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/win32_capture_occluder.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/win32_capture_text.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/window_capture_rules.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/window_capture_options.cpp")
    target_link_libraries(win32_window_capture PRIVATE user32 gdi32)
    glintfx_apply_compile_options(win32_window_capture)
endif()

# QA-SCREEN-CAPTURE C2b-4 (D-W8-39, D-W8-40, D-W8-41): the Windows side of capture_known_color_smoke, the
# SAME name and the SAME source (tests/parity/capture_known_color_smoke.cpp, public API only, no #if) as the
# container fixture of the Linux side, so check_test_parity.py pairs them by name with no exception line.
# The ctest runs the DRIVER (tests/tools/run_capture_known_color_win32.py): it launches the capture tool, which
# launches the fixture, reads its window by PrintWindow and by BitBlt of the screen, and compares both against
# the fixture's own glReadPixels. Executes on the CI runner only (the window needs a real desktop, GODS_LAWS.md
# GL-09: never on the leader's live session); locally this target is only compiled (MSVC in a container).
# The Mesa opengl32 sits beside the fixture in ${builddir}/tests, like every GL test of this file.
# RUN_SERIAL: ANOTHER test window running in parallel could cover this one's client area, and the BitBlt
# would give a false OCLUIDA. (The output directory below lives in the build tree, and RUN_SERIAL also
# keeps any other test from touching it.)
if(WIN32)
    add_executable(capture_known_color_smoke "${CMAKE_CURRENT_SOURCE_DIR}/parity/capture_known_color_smoke.cpp")
    target_link_libraries(capture_known_color_smoke PRIVATE glintfx::glintfx)
    glintfx_apply_compile_options(capture_known_color_smoke)
    glintfx_copy_runtime_dlls_after_build(capture_known_color_smoke)
    add_test(
        NAME capture_known_color_smoke
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_capture_known_color_win32.py"
            "$<TARGET_FILE:win32_window_capture>" "$<TARGET_FILE:capture_known_color_smoke>"
            "${CMAKE_CURRENT_BINARY_DIR}/capture_known_color_win32_out"
    )
    # LABELS unit, not consume (D-W8-60): the `consume` label exists for gates that link a PLAIN consumer
    # against the sanitized library, which fails by construction under ASan. This test builds its fixture
    # and its tool through glintfx_apply_compile_options, so both are sanitized themselves (and the driver
    # is Python), and the job windows-sanitizer already runs a real window and a SW_HIDE child under ASan
    # (win32_first_present_maps_test). The rule of that job (ctest -L '^unit$') now reaches the capture.
    set_tests_properties(capture_known_color_smoke PROPERTIES LABELS unit RUN_SERIAL TRUE TIMEOUT 600)
endif()

# CLAIM-CITATIONS sub-fatia E0 (docs/plano-w7c-adendo-revalidacao.md
# sec. 3.E, decisao D-A8): analisador lexico de CMake so', consumido
# por test_name_inventory.py (E1) logo abaixo e pelos tres leitores de
# comentario CMake que existiam antes desta fatia (check_selftest_
# orphan.py, check_win32_test_link.py, check_facade_export_boundary.py
# - E1b/E1c). Hermetico (sem docker/toolchain externa), mesmo idioma
# de collect_measured_selftest logo acima neste arquivo: so' o
# --selftest e' registrado, nunca chamado com --check em lugar
# nenhum ainda (a leitura real, tests/CMakeLists.txt, e' exercida
# pelos tres leitores que o consomem, cada um com o proprio ctest).
add_test(
    NAME cmake_lexer_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/cmake_lexer.py" --selftest
)
set_tests_properties(cmake_lexer_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# CLAIM-CITATIONS sub-fatia E1: inventario fechado de nomes de teste
# (add_test(NAME ...)/glintfx_add_test() de tests/CMakeLists.txt via
# cmake_lexer, fixturas do container, casos GLINTFX_TEST do harness
# proprio) - fundacao que E3 (abaixo) consome para validar toda
# citacao "Proved by: <nome>" em cabecalho publico. Renomeado de
# claim_citations_selftest para test_name_inventory_selftest em E3
# (24/09/2026) - a mesma convencao um-script-um-selftest que cmake_
# lexer_selftest/citation_grammar_selftest
# ja seguem neste arquivo; o nome "claim_citations_selftest" passa a
# pertencer ao proprio check_claim_citations.py, logo abaixo.
add_test(
    NAME test_name_inventory_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_name_inventory.py" --selftest
)
set_tests_properties(test_name_inventory_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# CLAIM-CITATIONS sub-fatia E3 (docs/plano-w7c.md sec. 3.E; docs/plano-
# w7c-adendo-revalidacao.md sec. 3.E): o portao real. claim_citations_
# test varre include/**/*.hpp atras do vocabulario fechado de D15
# (igualdade entre sistemas / medicao) e reprova qualquer alegacao sem
# uma das tres formas de citacao (teste citado, static_assert nomeado,
# "by construction") nem excecao valida em tests/claim_exceptions.txt -
# GODS_LAWS.md GL-40 (piso de varredura nao-vazia) aplicado tambem ao
# proprio arquivo de excecoes (regra de morte identica a check_test_
# parity.py's own alias hygiene, C3).
# glintfx-nested-build: heavy - o --check varre include/**/*.hpp e mediu 57,13 s no Arch estatico (mediana 8,22 s em 179 amostras de 13 runs); trinco por MEDICAO (run 38247951304, Arch estatico, o run em que quatro testes deram Timeout, acima da regua de 40 s do ctest_aggregate.py; MEASURED_HEAVY em check_ctest_parallel_policy.py, EMBED-WIN-TIMEOUT D-W8-529), vira `PROCESSORS n` medido
add_test(
    NAME claim_citations_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_claim_citations.py"
        --check "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(claim_citations_test PROPERTIES LABELS consume RESOURCE_LOCK glintfx_nested_build)
# TIMEOUT override, MEASURED not guessed (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep are
# written at embed_win_test): worst completed time 57.13 s (above); rule 4: 3 x 57.13 = 171.39 -> 180 s.
set_tests_properties(claim_citations_test PROPERTIES TIMEOUT 180)

# glintfx-nested-build: heavy - o --selftest mediu 52,11 s no Arch estatico (mediana 7,58 s em 179 amostras de 13 runs); trinco por MEDICAO (run 38247951304, Arch estatico, o run em que quatro testes deram Timeout, acima da regua de 40 s do ctest_aggregate.py; MEASURED_HEAVY em check_ctest_parallel_policy.py, EMBED-WIN-TIMEOUT D-W8-529), vira `PROCESSORS n` medido
add_test(
    NAME claim_citations_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_claim_citations.py" --selftest
)
set_tests_properties(claim_citations_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    RESOURCE_LOCK glintfx_nested_build
    FAIL_REGULAR_EXPRESSION "FALHOU")
# TIMEOUT override, MEASURED not guessed (EMBED-WIN-TIMEOUT, D-W8-526; the rule and the sweep are
# written at embed_win_test): worst completed time 52.11 s (above); rule 4: 3 x 52.11 = 156.33 -> 180 s.
set_tests_properties(claim_citations_selftest PROPERTIES TIMEOUT 180)

# HEADER-DOC-PATHS (order of the CTO, 12/12/2026; section 8 of the CTO decision on rule B): the gate
# reads the comments of the installed headers and of the generated-header template, and refuses a
# citation that does not exist (rule A) or that the consumer does not receive (rule B: anything the
# package does not install, docs/ and README.md included). The citations already in the tree are
# capped per file by tests/header_doc_refs_exceptions.txt. Its selftest and the gate over the tree
# (--check on PROJECT_SOURCE_DIR, the same root the other tree gates take) are both registered.
add_test(
    NAME header_doc_refs_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_header_doc_refs.py" --selftest
)
set_tests_properties(header_doc_refs_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")
add_test(
    NAME header_doc_refs_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_header_doc_refs.py" --check "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(header_doc_refs_test PROPERTIES LABELS consume)

# HEADER-INTERNAL-IDS: no public header of include/ (nor the generated-header template) names an
# internal identifier: a law code, a decision code or a backlog item of TODO.md. Its selftest and
# the gate over the tree are both registered.
add_test(
    NAME header_internal_ids_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_header_internal_ids.py" --selftest
)
set_tests_properties(header_internal_ids_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")
add_test(
    NAME header_internal_ids_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_header_internal_ids.py" --check
        "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(header_internal_ids_test PROPERTIES LABELS consume)

# DOCS-COUNT-VOCAB sub-fatia D1b (achado do main, 24/09/2026,
# check_selftest_orphan_test #223): citation_grammar.py declara
# --selftest no proprio analisador desde a D1, mas nenhum add_test()
# o citava - o portao de orfaos (GATE-SELFTEST-ORFAO) pegou certo.
# Registrado aqui, sem guarda de sistema (GL-04) e sem excecao em
# selftest_orphan_exceptions.txt - o registro e' o conserto, nao uma
# excecao a documentar.
add_test(
    NAME citation_grammar_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/citation_grammar.py" --selftest
)
set_tests_properties(citation_grammar_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# PLAN-SCOPE-COLUMNS sub-fatia F4 (docs/plano-w7c.md sec. 3.F, "Nasce
# / muda": tests/CMakeLists.txt (plan_scope_diff_test com rotulo
# consume, e o _selftest)). check_plan_scope_diff.py existia desde
# 06/09/2026 sem NENHUM add_test() o citando (GATE-SELFTEST-ORFAO
# achou o orfao no dia em que nasceu, 10/09/2026 - exceção reservada em
# tests/tools/selftest_orphan_exceptions.txt, apagada neste mesmo
# commit). plan_scope_diff_test roda o modo --audit (F0): varre TODO
# docs/plans/plano-*.md contra o esquema v1 e tests/plan_scope_legacy.txt,
# nunca uma linha so - o modo --compare (fechamento de UMA fatia
# especifica) continua sendo ferramenta manual, exercida pelo proprio
# --selftest (a maioria dos controles via real_main()) e por quem fecha
# uma fatia, nao um ctest automatico contra um marcador fixo. Registrado
# UNGUARDED (le texto e git, nao constroi nada - GODS_LAWS.md GL-04),
# mesma forma de claim_citations_test acima.
add_test(
    NAME plan_scope_diff_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_plan_scope_diff.py"
        --audit --root "${PROJECT_SOURCE_DIR}"
)
set_tests_properties(plan_scope_diff_test PROPERTIES LABELS consume)

add_test(
    NAME plan_scope_diff_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_plan_scope_diff.py" --selftest
)
set_tests_properties(plan_scope_diff_selftest PROPERTIES
    LABELS "selftest;ferramenta_ci"
    # --selftest e' parameterless por convencao (mesma forma dos outros
    # _selftest deste arquivo). Desde 450d9288, os defaults de --absences
    # e --todo partem da raiz do repositorio (REPO_ROOT, pela localizacao
    # do script), nunca do CWD: este WORKING_DIRECTORY ja nao e' o que os
    # faz resolver. Continua valendo para os dois controles que chamam
    # real_main() SEM --root (MARCADOR-TESTE e MARCADOR-COMUM), cujo
    # --root default "." e' o CWD. O CWD do CTest, sem esta propriedade,
    # e' o diretorio de BUILD (achado ao registrar isto de verdade, F4).
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    FAIL_REGULAR_EXPRESSION "FALHOU")

# WL-ACK-SMOKE-BLUNT, sub-fatias A1+A2 (docs/plano-w7c.md SS3.A,
# docs/plano-w7c-adendo-revalidacao.md SS3.A) - wire_relay_selftest
# proves the relay's transport+decoder atoms in transparent mode (A1)
# and the rule engine R1/R2 + error injector atoms (A2), tests/
# container/wire_relay/*.cpp (GODS_LAWS.md GL-17: um arquivo por
# atomo). Unlike every OTHER *.cpp under tests/container/, these do
# NOT enter the compile-only glintfx_container_smokes OBJECT library
# (tests/container/CMakeLists.txt) - that second listing is WL-ACK-
# SMOKE-BLUNT's sub-fatia A0, explicitly out of scope for A1/A2 (docs/
# plano-w7c-adendo-revalidacao.md SS3.A table). This target instead
# runs DIRECTLY on the host, the same way every other *_selftest in
# THIS file already does: GODS_LAWS.md GL-09's own socketpair-only
# exception (see wire_relay_selftest.cpp's own header comment) - no
# compositor, no container, no wayland-0, no XDG_RUNTIME_DIR; the
# autoteste uses only socketpair() and a fake upstream this process
# writes itself.
#
# if(UNIX): socketpair()/sendmsg()/recvmsg()/SCM_RIGHTS are POSIX -
# WL-ACK-SMOKE-BLUNT is Wayland-only by this project's own GL-05 (no
# X11, no Windows Wayland), so this target simply does not exist on
# Windows (parity exception SEM-PENDENCIA, tests/parity_exceptions.txt).
if(UNIX)
    add_executable(wire_relay_selftest
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_decoder.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_object_table.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_rule_engine.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_error_injector.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_transport.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_relay_pipeline.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_message.cpp"
        # A3c (docs/plano-w7c.md SS3.A): o motor de multiplexacao
        # multi-cliente que wire_relay_a3c_selftest.cpp exercita - nao
        # e um atomo socketpair-puro como os sete acima (accept()/
        # connect() de verdade sobre soquetes AF_UNIX de teste, ver o
        # cabecalho daquele arquivo), mas continua fora do container
        # (GL-09 permite, mesma excecao "soquete AF_UNIX de teste,
        # nunca wayland-0" que o resto deste alvo ja usa).
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_relay_connection_set.cpp"
        # GODS_LAWS.md GL-17/L-34 applied to the TEST too (team-lead's
        # A2 review, 24/09/2026): one selftest source per sub-fatia,
        # sharing wire_test_encoders.hpp's inline glue instead of one
        # 557-line file - both compile into this SAME executable
        # (GLINTFX_TEST's self-registration collects cases from every
        # TU linked in, ctest still sees one "wire_relay_selftest").
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_relay_a1_selftest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_relay_a2_selftest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_relay_a3c_selftest.cpp"
        # QA-SCREEN-CAPTURE P1 (D-W8-20/D-W8-32): the relay keeps the
        # last COMMITTED wl_shm buffer of each surface (snapshot) and
        # saves it when the client leaves (frame writer), a verdict atom
        # judges the count; the three selftests below (snapshot,
        # writer, whole relay) drive them over memfd pixels written by
        # hand. Same
        # executable on purpose - one selftest source per sub-fatia.
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_shm_snapshot.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_frame_writer.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_capture_verdict.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_relay_shm_snapshot_selftest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_relay_shm_writer_selftest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_relay_shm_capture_selftest.cpp"
        # WIRE-RELAY-FD-PASSTHROUGH (D-W8-F07): a message with a descriptor reaches the other
        # side with it, in both directions, even on an interface the relay does not model.
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_relay_fd_passthrough_selftest.cpp"
        # SUITE-TMPDIR-PATHS (fix1): scratch_dir itself, the test-only folder the cases above use,
        # leaves nothing behind in TMPDIR when it cannot open its own descriptor.
        "${CMAKE_CURRENT_SOURCE_DIR}/container/wire_relay/wire_scratch_dir_selftest.cpp"
    )
    target_link_libraries(wire_relay_selftest PRIVATE glintfx_test_harness)
    glintfx_apply_compile_options(wire_relay_selftest)
    # glintfx-blob: fora - binario C++ (nao e' script --selftest); roda no estagio de build/ctest
    add_test(NAME wire_relay_selftest COMMAND wire_relay_selftest)
    # Both labels, on purpose (team-lead's finding, 24/09/2026): this
    # is a compiled C++ binary doing real low-level I/O (socketpair,
    # recvmsg/sendmsg/SCM_RIGHTS, raw memcpy) - exactly what stage_
    # sanitizer's `ctest -L '^unit$'` filter (tools/preci.sh) exists to
    # exercise under ASan/UBSan, unlike every OTHER *_selftest in this
    # file (Python/shell gate self-tests, LABELS selftest only - see
    # this same commit's own sweep in TODO.md/the report for which of
    # those also do real memory/IO work). Without "unit" here, the
    # sanitizer stage never ran this binary at all - proven absent
    # (ctest -N -L '^unit$' on build-preci-sanitize) before this line,
    # present after.
    set_tests_properties(wire_relay_selftest PROPERTIES LABELS "selftest;unit")
endif()

# R2D-FILL-POLYGON, P4: a classificação exata de um par de arestas (D-WP1-0215, unidade do piso).
glintfx_add_test(polygon_pair_test)
target_include_directories(polygon_pair_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_pair_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_pair_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)

# R2D-FILL-POLYGON, P4: a varredura com as rodadas de arredondamento e o teto interno (D-WP1-0215, D-WP1-0225).
glintfx_add_test(polygon_crossings_test)
target_include_directories(polygon_crossings_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_crossings_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_crossings_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)

# R2D-FILL-POLYGON, P4: heap de eventos da onda de varredura (D-WP1-0284, E4).
glintfx_add_test(sweep_event_queue_test)
target_include_directories(sweep_event_queue_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(sweep_event_queue_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(sweep_event_queue_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
# TIMEOUT 120 s (D-WP1-0284, Emenda 2 §5): teto de tempo da unidade, por cima do contador de custo.
set_tests_properties(sweep_event_queue_test PROPERTIES TIMEOUT 120)

# R2D-FILL-POLYGON, P4: árvore AA do estado da onda de varredura (D-WP1-0284, E5).
glintfx_add_test(sweep_status_tree_test)
target_include_directories(sweep_status_tree_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(sweep_status_tree_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(sweep_status_tree_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
# TIMEOUT 120 s (D-WP1-0285, Emenda 3): the local check keeps the 2^16 run inside it, in Release and Debug.
set_tests_properties(sweep_status_tree_test PROPERTIES TIMEOUT 120)

# R2D-FILL-POLYGON, P4: o lado de um ponto da varredura, a ordem dos segmentos e os comparadores da árvore (D-WP1-0284, E6 a E8).
glintfx_add_test(sweep_side_test)
target_include_directories(sweep_side_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(sweep_side_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(sweep_side_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
)
set_tests_properties(sweep_side_test PROPERTIES TIMEOUT 120)

# R2D-FILL-POLYGON, P4: a ordem exata dos cruzamentos (D-WP1-0283), contra um oráculo de inteiros de 64 bits.
glintfx_add_test(crossing_order_test)
target_include_directories(crossing_order_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(crossing_order_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(crossing_order_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
)
# TIMEOUT 120 s (D-WP1-0284, Emenda 2 §5): teto de tempo da unidade, por cima do contador de custo.
set_tests_properties(crossing_order_test PROPERTIES TIMEOUT 120)

# The polygon and PNG tests below and above are CPU only (no file, port, display, thread or time limit in an assert), so
# they take no RESOURCE_LOCK. TIMEOUT 210: 3 x 64.9 s (Windows static, run 52187524915), in steps of 30 s.
set_tests_properties(polygon_crossings_test PROPERTIES TIMEOUT "$<IF:$<CONFIG:Debug>,600,210>")
glintfx_add_test(polygon_crossings_ceiling_test)
target_include_directories(polygon_crossings_ceiling_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_crossings_ceiling_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_crossings_ceiling_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
# TIMEOUT pela regra 4 do repositorio (Emenda 34), com a pior medida, que e a do CI Windows: as rodadas
# ASan e Debug do run 47940714281 deram Timeout em 60,01 s, sem duracao final. A pior medida e, portanto,
# um limite inferior de 60,01 s; 3 x 60,01 = 180,03, arredondado para cima em degraus de 30 s = 210 s.
# Refazer com a duracao real quando um run terminar com este teste concluido. O TIMEOUT do
# polygon_crossings_test nao muda.
set_tests_properties(polygon_crossings_ceiling_test PROPERTIES TIMEOUT "$<IF:$<CONFIG:Debug>,600,210>")

# R2D-FILL-POLYGON, P4: medição das famílias hostis (D-WP1-0253, emendas 0281 e 0282). Mesmas fontes da
# varredura de polygon_crossings_test; TIMEOUT 300 s em Release e 600 s em Debug (D-WP1-0304, ver o
# comentário junto de set_tests_properties abaixo).
glintfx_add_test_executable(polygon_crossings_hostile_test)
target_include_directories(polygon_crossings_hostile_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_crossings_hostile_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_crossings_hostile_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
# TIMEOUT por configuração (D-WP1-0304, Emenda 5 de ordem-fill-polygon-p4-custo.md; líder, 06/12/2026 05:12,
# verbatim: "600 s só em depuração (Recomendado)"). Medidas: o hostil em Debug levou 220 s e 300,1 s (o
# segundo acima do TIMEOUT antigo de 300 s); a varredura da lib levou 213 s. Release continua em 300 s.
# $<CONFIG:Debug> é o mesmo genex que GlintfxLibrary.cmake usa para separar Debug de Release, e vale tanto
# em gerador de um config (Ninja) quanto em multi-config (MSVC).
# Tres pedacos (Emenda 29 e 30, D-WP1-0310): um executavel, tres registros, cada um com um grupo fixo de
# familias inteiras (o precedente e o png_hostile_sweep_test). Medidas sob ASan, isolado na fila, com a
# calibracao G4 incluida: _shard_0 (H1 v2) e a medir; ver as medidas no relatorio da Emenda 30. Cada pedaco
# tem o mesmo TIMEOUT de antes, sem mudanca: $<IF:$<CONFIG:Debug>,600,300>.
set(glintfx_polygon_hostile_shards 3)
math(EXPR glintfx_polygon_hostile_last "${glintfx_polygon_hostile_shards} - 1")
foreach(glintfx_polygon_hostile_shard RANGE ${glintfx_polygon_hostile_last})
    add_test(NAME polygon_crossings_hostile_test_shard_${glintfx_polygon_hostile_shard}
             COMMAND polygon_crossings_hostile_test
                     --shard=${glintfx_polygon_hostile_shard}/${glintfx_polygon_hostile_shards})
    set_tests_properties(polygon_crossings_hostile_test_shard_${glintfx_polygon_hostile_shard}
                         PROPERTIES LABELS unit TIMEOUT "$<IF:$<CONFIG:Debug>,600,300>")
endforeach()

# R2D-FILL-POLYGON, P3: as arestas dos contornos e a ordem de varredura (D-WP1-0225, posições float).
glintfx_add_test(polygon_edges_test)
target_include_directories(polygon_edges_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_edges_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_edges_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_2d_report.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)

# R2D-FILL-POLYGON, P5: número de voltas e regra de preenchimento (D-WP1-0209, D-WP1-0224).
glintfx_add_test(polygon_winding_test)
target_include_directories(polygon_winding_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_winding_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_winding_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
set_tests_properties(polygon_winding_test PROPERTIES TIMEOUT 120)

# R2D-FILL-POLYGON, P5b: a fronteira do conjunto pintado (D-WP1-0207 a D-WP1-0209). Mesmas fontes
# da P4 e da P5a, mais as unidades de polygon_boundary.
glintfx_add_test(polygon_boundary_test)
target_include_directories(polygon_boundary_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_boundary_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_boundary_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
set_tests_properties(polygon_boundary_test PROPERTIES TIMEOUT 120)

glintfx_add_test(polygon_corners_test)
target_include_directories(polygon_corners_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_corners_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_corners_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_view.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
set_tests_properties(polygon_corners_test PROPERTIES TIMEOUT 240)

# R2D-FILL-POLYGON, P5c-1 (Emenda 31): os quatro casos de custo do corners saem do polygon_corners_test,
# movidos sem recorte, para tres registros (_shard_0 convexo, _shard_1 pente, _shard_2 espiral e faixas),
# no molde do hostil. Cada registro segue a regra 4 do repositorio: TIMEOUT de 3 vezes a pior medida sob
# ASan, arredondado em degraus de 30 s (medidas na linha de cada registro abaixo). O polygon_corners_test
# mantem TIMEOUT 240 s sem mudanca.
glintfx_add_test_executable(polygon_corners_cost_test)
target_include_directories(polygon_corners_cost_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_corners_cost_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_corners_cost_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_view.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
set(glintfx_corners_cost_shards 3)
# TIMEOUT por registro, regra 4 do repositorio: 3 vezes a pior medida sob ASan, isolado na fila, em degraus de
# 30 s. Registro 0 (convexo 2^16) 99,3 s -> 300 s; registro 1 (pente 2^14) 98,3 s -> 300 s; registro 2 (espiral
# 2^12 e faixas 2^13) 33,3 s -> 120 s.
set(glintfx_corners_cost_timeouts 300 300 120)
math(EXPR glintfx_corners_cost_last "${glintfx_corners_cost_shards} - 1")
foreach(glintfx_corners_cost_shard RANGE ${glintfx_corners_cost_last})
    add_test(NAME polygon_corners_cost_test_shard_${glintfx_corners_cost_shard}
             COMMAND polygon_corners_cost_test --shard=${glintfx_corners_cost_shard}/${glintfx_corners_cost_shards})
    set_tests_properties(polygon_corners_cost_test_shard_${glintfx_corners_cost_shard}
                         PROPERTIES LABELS unit)
    list(GET glintfx_corners_cost_timeouts ${glintfx_corners_cost_shard} glintfx_corners_cost_timeout)
    set_tests_properties(polygon_corners_cost_test_shard_${glintfx_corners_cost_shard}
                         PROPERTIES TIMEOUT ${glintfx_corners_cost_timeout})
endforeach()

glintfx_add_test(polygon_monotone_test)
target_include_directories(polygon_monotone_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_monotone_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_monotone_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone_regions.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_view.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
set_tests_properties(polygon_monotone_test PROPERTIES TIMEOUT 240)

glintfx_add_test(monotone_triangles_test)
target_include_directories(monotone_triangles_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(monotone_triangles_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(monotone_triangles_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/monotone_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone_regions.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_view.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
set_tests_properties(monotone_triangles_test PROPERTIES TIMEOUT 240)

# P7 (Emenda 19, Emenda 20): the pipeline of one call, from the edges to the triangles. Two
# executables share the sources: the cases and the random oracle, and the scale family. Neither takes
# a RESOURCE_LOCK, so they run in parallel with the rest of the suite.
set(GLINTFX_P7_SOURCES
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_triangulation.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/monotone_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone_regions.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_view.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
glintfx_add_test(polygon_triangulation_test)
target_include_directories(polygon_triangulation_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_triangulation_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_triangulation_test PRIVATE ${GLINTFX_P7_SOURCES})
set_tests_properties(polygon_triangulation_test PROPERTIES TIMEOUT "$<IF:$<CONFIG:Debug>,600,300>")

glintfx_add_test(polygon_triangulation_scale_test)
target_include_directories(polygon_triangulation_scale_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(polygon_triangulation_scale_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(polygon_triangulation_scale_test PRIVATE ${GLINTFX_P7_SOURCES})
set_tests_properties(polygon_triangulation_scale_test PROPERTIES TIMEOUT "$<IF:$<CONFIG:Debug>,600,300>")

# P8 (Emenda 21): the rule-6 refusal of fill_polygon, one star, in its own executable.
glintfx_add_test(renderer_2d_impl_polygon_refusal_test)
add_dependencies(renderer_2d_impl_polygon_refusal_test glintfx_gl_functions_generated)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_image_resolver.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/image_resolution.cpp"
)
target_include_directories(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_pixel_vertices.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_list_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_store.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_frame_output.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_stack.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_rect.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_clip.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_polygon.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_call_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_triangulation.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/monotone_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_monotone_regions.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corners.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_view.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_corner_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_state.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_boundary_emit.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_winding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_crossings.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_rebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_piece.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_pair.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_cross_point.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/polygon_edges.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_band.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_wave_pairs.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_event_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_status_tree.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/sweep_side.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/crossing_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/embedded_program.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_block_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_glsl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_state_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_stencil_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/vertex_stream.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_segment.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_buffer.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_batch.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/piece_list.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/draw_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_report_tally.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/piece_refusal.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_2d_report.cpp"
)
target_compile_definitions(renderer_2d_impl_polygon_refusal_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_rect_geometry.cpp"
)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_ellipses.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_outline.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_frame.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/ellipse_triangles.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_parameters.cpp"
)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_shadows.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/shadow_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/surface_stencil.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/own_gl_errors.cpp"
)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_line_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_line_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/stroke_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/arc_segments.cpp"
)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_release_queue.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_release.cpp"
)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/fan_indices.cpp")
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_kept.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_update_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_chain.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_impl_textures.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_reader_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/projective_quad.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/exact_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/filtered_cross.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_uv.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_region_check.cpp"
)
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE "${PROJECT_SOURCE_DIR}/src/draw2d/textured_quad_corners.cpp")
target_sources(renderer_2d_impl_polygon_refusal_test PRIVATE "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp")
# TIMEOUT pela regra 4 (Emenda 38): 3 x 62,14 s = 186,42 s, arredondado para cima em degraus de 30 s =
# 210 s nos modos lentos (Debug e sanitizer, GLINTFX_SANITIZE definido); 30 s no normal. A recusa leva
# a varredura ate o teto de 2^17 pontos, o mesmo caminho do polygon_crossings_ceiling_test.
if(GLINTFX_SANITIZE)
  set(glintfx_refusal_timeout 210)
else()
  set(glintfx_refusal_timeout "$<IF:$<CONFIG:Debug>,600,30>")
endif()
set_tests_properties(renderer_2d_impl_polygon_refusal_test PROPERTIES TIMEOUT "${glintfx_refusal_timeout}")

# R2D-TEXTURE A1 (atlas draw, C1 of docs/auditoria-api-atlas-draw.md): the reasons about who reads an atlas texture,
# in the order draw_atlas_image() asks them (texture_reader_check.cpp), proved one case per reason.
glintfx_add_test(atlas_receipt_check_test)
add_dependencies(atlas_receipt_check_test glintfx_gl_functions_generated)
target_include_directories(atlas_receipt_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(atlas_receipt_check_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_reader_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)

# R2D-ATLAS-QUAD A2, Emenda 1 (c1): the public handle hands the receipt of a moved-from atlas on, once, as texture_not_open.
# The facade and the real read_atlas_receipt() are compiled here; the frame machine is a fake that records its call.
glintfx_add_test(renderer_2d_facade_atlas_test)
add_dependencies(renderer_2d_facade_atlas_test glintfx_gl_functions_generated)
target_include_directories(renderer_2d_facade_atlas_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(renderer_2d_facade_atlas_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_facade.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/renderer_2d_facade_atlas.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_atlas_facade.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_2d_facade.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_atlas_cells.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_atlas_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_zero_fill.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/own_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_sampling.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_reduce.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/mipmap_chain.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_allocator.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_allocator_impl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/atlas_cell.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/atlas_extrude.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/kept_texels.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_request_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_geometry.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/atlas_slots.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/texture_request_check.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/pixel_premultiply.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
)
target_compile_definitions(renderer_2d_facade_atlas_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# Selftests of the Ubuntu image scripts (C1 and copy of the sources, CLO conditions C2-C5). Each
# selftest runs with a fake apt and a fake copy in a temporary directory; no network, no image.
# resolve_fontes_selftest is Linux-only by design: its fake apt is a script with a shebang
# (Windows does not run it) and resolve_fontes.py uses os.killpg (POSIX only). The ubuntu image
# is the only place where apt exists. Declared absence on Windows, same pattern as
# win32_runner_probe_test above; the configure log says so, and the Linux legs of ci.yml run it.
if(UNIX)
    # glintfx-nested-build: heavy - o selftest roda resolve_fontes.py com fake apt e copia; mediu 45,4 a 45,9 s no CI do servidor (20/12/2026), acima da regua de 40 s do ctest_aggregate.py; trinco por MEDICAO (MEASURED_HEAVY em check_ctest_parallel_policy.py)
    add_test(
        NAME resolve_fontes_selftest
        COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/../tools/ci/imagem/ubuntu/resolve_fontes.py" --selftest
    )
    set_tests_properties(resolve_fontes_selftest PROPERTIES LABELS "selftest;ferramenta_ci" RESOURCE_LOCK glintfx_nested_build)
else()
    message(STATUS "glintfx: resolve_fontes_selftest skipped (Linux-only: fake apt with shebang and os.killpg; runs in the ubuntu image, see tools/ci/imagem/ubuntu/resolve_fontes.py)")
endif()

add_test(
    NAME confere_fonte_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tools/ci/imagem/ubuntu/confere_fonte.py" --selftest
)
set_tests_properties(confere_fonte_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# C-heap seam (S5C-OPEN-NOTHING-MADE, revisao R2 A4): default_atlas_memory() and default_batch_allocator() reach the C heap
# through core/heap_c.hpp. A target that compiles those headers' users without linking glintfx needs the seam's definition
# here, the same shape as kept_texels.cpp above. renderer_2d_facade_refusal_test is not in this list: it defines the seam
# itself, to count it.
foreach(_glintfx_heap_c_target IN ITEMS
        atlas_allocator_impl_test atlas_geometry_test atlas_slots_test kept_texels_test piece_list_test
        renderer_2d_impl_test shadow_group_test texture_atlas_facade_test texture_atlas_test
        texture_release_queue_test texture_release_test texture_update_region_test texture_update_test
        texture_upload_test triangle_batch_test triangle_store_test vertex_stream_test)
    target_sources(${_glintfx_heap_c_target} PRIVATE "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp")
endforeach()

# IMG-FUZZ, commit 1 (D-WP1-0227..0231): the libFuzzer targets. Only under GLINTFX_FUZZ, so the
# default build never sees the clang fuzzer runtime.
if(GLINTFX_FUZZ)
    add_subdirectory(fuzz)
endif()

# APP-RUN 3 (os-app-run-3.md criteria 7, 7a-7d): the compile-time matrix of the five method shapes
# and of gltfx_app_methods. No window; it tests app_bind.hpp.
glintfx_add_test(app_bind_test)
target_include_directories(app_bind_test PRIVATE "${PROJECT_SOURCE_DIR}/src")

# APP-RUN 3, criterion 7a (decided by the leader, explicit form): a final class is refused by name, and the
# compiler output carries the sentence the framework promises. The command is the compiler itself, syntax only.
# The house executor checks a NONZERO exit (a compiler has no fixed failure code) and the literal fragment
# (EXPECT_FRAGMENT, no regex). The twin below compiles the same program with a non-final class and must exit 0.
if(MSVC)
    set(glintfx_app_syntax_only /Zs "${CMAKE_CXX23_STANDARD_COMPILE_OPTION}" "/I${PROJECT_SOURCE_DIR}/include" "/I${GLINTFX_GENERATED_INCLUDE_DIR}")
else()
    set(glintfx_app_syntax_only -std=c++23 -fsyntax-only "-I${PROJECT_SOURCE_DIR}/include" "-I${GLINTFX_GENERATED_INCLUDE_DIR}")
endif()
add_test(NAME app_final_by_name_refused_test
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=nonzero"
        "-DEXPECT_FRAGMENT=a final class cannot be bound by name; use gltfx_app_methods"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_CXX_COMPILER}" ${glintfx_app_syntax_only}
        "${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/app_final_by_name.cpp")
set_tests_properties(app_final_by_name_refused_test PROPERTIES LABELS unit)
add_test(NAME app_nonfinal_by_name_compiles_test
    COMMAND "${CMAKE_CXX_COMPILER}" ${glintfx_app_syntax_only}
        "${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/app_nonfinal_by_name.cpp")
set_tests_properties(app_nonfinal_by_name_compiles_test PROPERTIES LABELS unit)
# APP-RUN 3, criterion 7a (the named refusal of a const game, bind and adopt): the same executor and the same syntax-only
# compiler as above; the fragment is the sentence the header's static_assert carries.
add_test(NAME app_const_by_name_refused_test
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=nonzero"
        "-DEXPECT_FRAGMENT=a const game cannot be bound by name; bind a non-const game"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_CXX_COMPILER}" ${glintfx_app_syntax_only}
        "${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/app_const_by_name.cpp")
set_tests_properties(app_const_by_name_refused_test PROPERTIES LABELS unit)
add_test(NAME app_const_adopt_refused_test
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=nonzero"
        "-DEXPECT_FRAGMENT=a const game cannot be adopted by name; adopt a non-const game"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_CXX_COMPILER}" ${glintfx_app_syntax_only}
        "${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/app_const_adopt.cpp")
set_tests_properties(app_const_adopt_refused_test PROPERTIES LABELS unit)
add_test(NAME app_const_final_by_name_refused_test
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=nonzero"
        "-DEXPECT_FRAGMENT=a const game cannot be bound by name; bind a non-const game"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_CXX_COMPILER}" ${glintfx_app_syntax_only}
        "${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/app_const_final_by_name.cpp")
set_tests_properties(app_const_final_by_name_refused_test PROPERTIES LABELS unit)
add_test(NAME app_const_table_bind_refused_test
    COMMAND "${CMAKE_COMMAND}" "-DEXPECT_EXIT=nonzero"
        "-DEXPECT_FRAGMENT=a const game cannot be bound through gltfx_app_methods; bind a non-const game"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake" --
        "${CMAKE_CXX_COMPILER}" ${glintfx_app_syntax_only}
        "${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/app_const_table_bind.cpp")
set_tests_properties(app_const_table_bind_refused_test PROPERTIES LABELS unit)

# APP-RUN 3 (os-app-run-3.md criteria 13 and 13a): a game handed over with adopt is deleted once on every exit.
# It opens a window, so it is registered ONLY on Windows, where it runs on the CI runner, the same as app_window_test
# (APP-RUN 2b). On Linux it runs ONLY in the container image (GL-09), never through ctest on the host: `ctest -N`
# on Linux does not list it. Its close case posts WM_CLOSE to the window by title (user32), so no input driver is
# linked here.
if(WIN32)
    add_executable(app_adopt_delete_test "${CMAKE_CURRENT_SOURCE_DIR}/app_adopt_delete_test.cpp")
    target_include_directories(app_adopt_delete_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(app_adopt_delete_test PRIVATE glintfx::glintfx glintfx_test_harness user32)
    glintfx_apply_compile_options(app_adopt_delete_test)
    glintfx_copy_runtime_dlls_after_build(app_adopt_delete_test)
    add_test(NAME app_adopt_delete_test COMMAND app_adopt_delete_test)
    set_tests_properties(app_adopt_delete_test PROPERTIES LABELS consume RUN_SERIAL TRUE)
endif()

# APP-RUN 2b (os-app-run-2.md criteria 4a, 4d and 4f): the run's own lines in the framework's event
# registry. Scripted ports, no window; compiles app_impl.cpp the same way app_run_test does.
glintfx_add_test(app_open_log_test)
target_include_directories(app_open_log_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(app_open_log_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/app/app_impl.cpp"
)
target_compile_definitions(app_open_log_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# APP-PUMP (os-app-pump-v2.md, criteria P1 to P6 and P8): gltfx_app::pump_events(), scripted ports,
# no window.
# Red first: the skeleton reads nothing and refuses nothing (GL-20). Same build as app_open_log_test.
glintfx_add_test(app_pump_test)
target_include_directories(app_pump_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(app_pump_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/app/app_impl.cpp"
)
target_compile_definitions(app_pump_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# APP-MAIN 2, criteria 9a and 9b (os-app-main-2.md, section 3): the stderr line of a failed run. Pure
# function over the error; compiles its own source the same way app_run_test does, no window.
glintfx_add_test(app_failure_line_test)
target_include_directories(app_failure_line_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(app_failure_line_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/app/app_failure_report.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
)
target_compile_definitions(app_failure_line_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# The one escape rule the failure line and the image event share (core/printable_escape.hpp): each
# class of byte, the UTF-8 lead-byte table, the cut that keeps units whole, and the no-allocation
# count. Pure function, no window.
glintfx_add_test(printable_escape_test)
target_include_directories(printable_escape_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(printable_escape_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
)
target_compile_definitions(printable_escape_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# APP-MAIN 2, criterion 17 (os-app-main-2.md, sections 3 and 4.3): the error box decision, a pure
# function over four facts. The box is a fake here; no dialog is ever shown by a test.
glintfx_add_test(app_error_box_decision_test)
target_include_directories(app_error_box_decision_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(app_error_box_decision_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/app/app_error_box.cpp"
)
target_compile_definitions(app_error_box_decision_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# APP-MAIN 2, step 4 (os-app-main-2.md, section 6): the body of gltfx_run_main through the run_main_with
# seam, with fake ports; no window. Compiles argument_list.cpp directly, as app_run_test compiles its atoms.
glintfx_add_test(app_run_main_test)
target_include_directories(app_run_main_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(app_run_main_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/core/argument_list.cpp"
    "${PROJECT_SOURCE_DIR}/src/app/app_error_box.cpp"
    "${PROJECT_SOURCE_DIR}/src/app/app_failure_report.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/printable_escape.cpp"
)
target_compile_definitions(app_run_main_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# APP-MAIN 2, criterion 9b and step 3 (os-app-main-2.md, sections 3 and 6): the registry names the steps
# "callbacks" and "run". Compiles app_impl.cpp directly, as app_open_log_test does.
glintfx_add_test(app_failed_step_test)
target_include_directories(app_failed_step_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(app_failed_step_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/app/app_impl.cpp"
)
target_compile_definitions(app_failed_step_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# APP-MAIN 2, criteria 11a and 11b (os-app-main-2.md, section 3). Built WITHOUT the test harness, because
# the harness defines main and these programs need to define it themselves or get it from main.hpp.
add_executable(app_main_handled_test "${CMAKE_CURRENT_SOURCE_DIR}/app_main_handled_test.cpp")
target_link_libraries(app_main_handled_test PRIVATE glintfx::glintfx)
glintfx_apply_compile_options(app_main_handled_test)
add_test(NAME app_main_handled_test COMMAND app_main_handled_test)
set_tests_properties(app_main_handled_test PROPERTIES LABELS unit)

add_executable(app_main_no_system_header_test "${CMAKE_CURRENT_SOURCE_DIR}/app_main_no_system_header_test.cpp")
target_link_libraries(app_main_no_system_header_test PRIVATE glintfx::glintfx)
glintfx_apply_compile_options(app_main_no_system_header_test)
add_test(NAME app_main_no_system_header_test COMMAND app_main_no_system_header_test)
set_tests_properties(app_main_no_system_header_test PROPERTIES LABELS unit)

# APP-RUN 2b (os-app-run-2.md criteria 4b and 4c, pixel proof): app_window_test opens a REAL window through
# gltfx_run_app. Windows side only here (LABELS consume, RUN_SERIAL, as input_parity_test): the Linux side is
# the Wayland container fixture of this exact name (tests/container/Containerfile), never a second registration
# here (GL-09). _CRT_SECURE_NO_WARNINGS only on THIS target: the case reads GLINTFX_EMPTY_FRAME_EXPECT with
# std::getenv, the same reason present_empty_frame_parity_test gives.
if(WIN32)
    add_executable(app_window_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/app_window_test.cpp")
    target_include_directories(app_window_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(app_window_test PRIVATE glintfx::glintfx glintfx_test_harness)
    target_compile_definitions(app_window_test PRIVATE _CRT_SECURE_NO_WARNINGS)
    glintfx_apply_compile_options(app_window_test)
    glintfx_copy_runtime_dlls_after_build(app_window_test)
    add_test(NAME app_window_test COMMAND app_window_test)
    set_tests_properties(app_window_test PROPERTIES LABELS consume RUN_SERIAL TRUE)
endif()

# APP-RUN 2b, criterion 5 (os-app-run-2.md): app_input_test, on_event against window().input().events().
# Windows side only here, through SendInput (as input_parity_test); the Linux side is the container fixture.
if(WIN32)
    add_executable(app_input_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/app_input_test.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/parity/input_driver_win32.cpp")
    target_include_directories(app_input_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(app_input_test PRIVATE glintfx::glintfx glintfx_test_harness user32)
    glintfx_apply_compile_options(app_input_test)
    glintfx_copy_runtime_dlls_after_build(app_input_test)
    add_test(NAME app_input_test COMMAND app_input_test)
    set_tests_properties(app_input_test PROPERTIES LABELS consume RUN_SERIAL TRUE)
endif()

# APP-PUMP P7 (os-app-pump-v2.md, criterion P7): a real window that pumps events for three seconds in on_start and
# on_stop. Windows side only here, through SendInput (as app_input_test); the Linux side is the container fixture.
if(WIN32)
    add_executable(app_pump_window_test "${CMAKE_CURRENT_SOURCE_DIR}/parity/app_pump_window_test.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/parity/input_driver_win32.cpp")
    target_include_directories(app_pump_window_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(app_pump_window_test PRIVATE glintfx::glintfx glintfx_test_harness user32)
    glintfx_apply_compile_options(app_pump_window_test)
    glintfx_copy_runtime_dlls_after_build(app_pump_window_test)
    add_test(NAME app_pump_window_test COMMAND app_pump_window_test)
    set_tests_properties(app_pump_window_test PROPERTIES LABELS consume RUN_SERIAL TRUE TIMEOUT 120)
endif()

# TODO-DEP-ORDER (TODO.md item TODO-DEP-ORDER, wave INFRA-CI): reads the
# pre-requisite column of the TODO.md table and refuses a pre-requisite in
# a LATER wave of the same family (a new one, not in
# tests/todo_dep_order_legacy.txt, which only shrinks) and any dependency
# cycle. Pure python, no system guard: it runs the same on every platform,
# so it needs no tests/parity_exceptions.txt entry.
add_test(
    NAME todo_dep_order_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_todo_dep_order.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(todo_dep_order_test PROPERTIES LABELS consume)

add_test(
    NAME todo_dep_order_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_todo_dep_order.py" --selftest
)
set_tests_properties(todo_dep_order_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# TODO-TABLE-SHAPE (TODO.md item TABELA-DE-PENDENCIAS-NAO-TEM-PORTAO-DE-FORMA,
# wave WM13): every row of the "TABELA UNIFICADA" has exactly 10 cells when
# split on UNESCAPED pipes ("\|" does not separate); one table only; no
# blank line inside it; EOF right after its last row; floor of 500 data
# rows. Pure python, no system guard: same on every platform.
add_test(
    NAME todo_table_shape_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_todo_table_shape.py" "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(todo_table_shape_test PROPERTIES LABELS consume)

add_test(
    NAME todo_table_shape_selftest
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_todo_table_shape.py" --selftest
)
set_tests_properties(todo_table_shape_selftest PROPERTIES LABELS "selftest;ferramenta_ci")

# R2D-CLIP-RECT, C1 (GL-20, GL-17): the pixel atoms of a rectangular clip - the half-pixel rule,
# the clamp, the empty and refused cases, the y flip of the GL box (src/draw2d/clip_rect.cpp).
glintfx_add_test(clip_rect_test)
target_include_directories(clip_rect_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(clip_rect_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_rect.cpp"
)

# R2D-CLIP-RECT, C2 (GL-20, GL-17): the clip stack of a frame (nested intersection, depth ceiling,
# balanced invalid pushes, counted misuse) and the index table of a segment
# (src/draw2d/clip_stack.cpp, with the pixel atoms of clip_rect.cpp it uses).
glintfx_add_test(clip_stack_test)
target_include_directories(clip_stack_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(clip_stack_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_rect.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_stack.cpp"
)

# R2D-CLIP-SHAPE, F1 (GL-20, GL-17): the pure atoms of a turned, rounded clip shape - validity,
# CSS radius fit, bounds, signed distance and coverage, reduction for huge values
# (src/draw2d/clip_shape.cpp). No GL, no window.
glintfx_add_test(clip_shape_test)
target_include_directories(clip_shape_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(clip_shape_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape.cpp"
)

# STDIN-BYTES: o laco de leitura ate o fim e a fonte de cada sistema (stdin_read_chunk_posix, stdin_read_chunk_win).
# Os .cpp entram direto no alvo, como em error_report_rules_test. O mesmo nome de teste nos dois sistemas, cada um
# com o seu arquivo (GL-04).
if(UNIX)
    set(_glintfx_stdin_test_sources stdin_read_to_end_test.cpp
        "${PROJECT_SOURCE_DIR}/src/platform/stdin/stdin_read_chunk_posix.cpp")
elseif(WIN32)
    set(_glintfx_stdin_test_sources stdin_read_to_end_win_test.cpp
        "${PROJECT_SOURCE_DIR}/src/platform/stdin/stdin_read_chunk_win.cpp")
endif()
add_executable(stdin_read_to_end_test ${_glintfx_stdin_test_sources}
    "${PROJECT_SOURCE_DIR}/src/platform/stdin/stdin_read_to_end.cpp")
target_include_directories(stdin_read_to_end_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(stdin_read_to_end_test PRIVATE glintfx_test_harness)
glintfx_apply_compile_options(stdin_read_to_end_test)
add_test(NAME stdin_read_to_end_test COMMAND stdin_read_to_end_test)
set_tests_properties(stdin_read_to_end_test PROPERTIES LABELS unit TIMEOUT 60)

# STDIN-BYTES: a funcao publica gltfx_read_stdin_bytes le a entrada padrao do PROPRIO processo, entao cada caso
# roda em um processo filho (stdin_bytes_probe, que nao cria processo algum) com a entrada montada pelo script.
# Sem guarda de sistema (GL-04).
add_executable(stdin_bytes_probe "${CMAKE_CURRENT_SOURCE_DIR}/stdin_bytes_probe.cpp")
target_link_libraries(stdin_bytes_probe PRIVATE glintfx::glintfx)
glintfx_apply_compile_options(stdin_bytes_probe)
glintfx_copy_runtime_dlls_after_build(stdin_bytes_probe)
# R5(b): o segundo filho troca o operator new e conta o pedido do vetor do lado do consumidor.
add_executable(stdin_bytes_alloc_probe "${CMAKE_CURRENT_SOURCE_DIR}/stdin_bytes_alloc_probe.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/harness/png_alloc_counter.cpp")
target_include_directories(stdin_bytes_alloc_probe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(stdin_bytes_alloc_probe PRIVATE glintfx::glintfx)
glintfx_apply_compile_options(stdin_bytes_alloc_probe)
glintfx_copy_runtime_dlls_after_build(stdin_bytes_alloc_probe)
# glintfx-build-dir: private-subdir - tests/stdin_bytes_child/ (o script cria o arquivo de entrada so' ali)
add_test(NAME stdin_bytes_child_test
    COMMAND "${GLINTFX_PYTHON3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/stdin_bytes_child_test.py"
        "$<TARGET_FILE:stdin_bytes_probe>" "${CMAKE_CURRENT_BINARY_DIR}/stdin_bytes_child"
        "$<TARGET_FILE:stdin_bytes_alloc_probe>")
set_tests_properties(stdin_bytes_child_test PROPERTIES LABELS unit TIMEOUT 120)

# R2D-CLIP-SHAPE, F3a (GL-20, GL-17): the CPU side of the uniform block that carries a chain of
# shapes to the card (src/draw2d/clip_shape_buffer.cpp). No GL, no window.
glintfx_add_test(clip_shape_buffer_test)
target_include_directories(clip_shape_buffer_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(clip_shape_buffer_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_buffer.cpp"
)

# R2D-CLIP-SHAPE, F3b1 (GL-20, GL-17): the GL side of the clip block - the uniform block lookup, the
# binding point, the buffer and the alignment refusals - against a table of FAKE GL functions.
glintfx_add_test(clip_block_binding_test)
add_dependencies(clip_block_binding_test glintfx_gl_functions_generated)
target_include_directories(clip_block_binding_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(clip_block_binding_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_block_binding.cpp"
)

# R2D-CLIP-SHAPE, F3b2 (GL-20): the structure of the clip coverage snippet (block, fixed steps, literal
# loop bounds, no derivative, no discard of its own). The pixel values are proved in F5, in the container.
glintfx_add_test(clip_shape_glsl_test)
target_include_directories(clip_shape_glsl_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(clip_shape_glsl_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_glsl.cpp"
)

# FIM DESTE ARQUIVO, DE PROPOSITO (LAYERS-ORACLE-REPORT J2): a
# propriedade de DIRETORIO "TESTS" e' a lista, mantida pelo proprio
# CMake, de todo nome passado a add_test() neste diretorio ate aqui -
# por isso este bloco tem de ficar DEPOIS do ultimo add_test() do
# arquivo, nunca antes, senao testes adicionados depois dele ficariam
# de fora. APPEND (nunca set direto) preserva qualquer ENVIRONMENT que
# um teste especifico ja tenha declarado antes (ex.: GLINTFX_LAYERS_
# ORACLE em layers_oracle_test).
# TEXTO-SAIDA-AVISA-FALHA F1/F2 (GODS_LAWS.md GL-04): the pure partial-write loop runs on every
# system; the signal and errno cases are Linux only, the Win32 cases are Windows only. Each one-sided
# case has its twin declared in tests/parity_exceptions.txt.
glintfx_add_test(standard_stream_loop_test)
target_include_directories(standard_stream_loop_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
if(UNIX)
    glintfx_add_test(standard_stream_posix_test)
    target_include_directories(standard_stream_posix_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(standard_stream_posix_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/standard_stream.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/sigpipe_guard.cpp")
    glintfx_add_test(standard_stream_posix_errno_test)
    target_include_directories(standard_stream_posix_errno_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(standard_stream_posix_errno_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/standard_stream.cpp"
        "${PROJECT_SOURCE_DIR}/src/platform/wayland/sigpipe_guard.cpp")
elseif(WIN32)
    glintfx_add_test(win32_standard_stream_test)
    target_include_directories(win32_standard_stream_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_sources(win32_standard_stream_test PRIVATE
        "${PROJECT_SOURCE_DIR}/src/platform/win32/standard_stream.cpp")
endif()

# R2D-CLIP-SHAPE, F3b4 (GL-20, GL-17): the payload of a segment's chains - aligned offsets, the table
# of offsets, the allocator and the chain refusals (src/draw2d/clip_chain_segment.cpp). No GL.
glintfx_add_test(clip_chain_segment_test)
target_include_directories(clip_chain_segment_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_sources(clip_chain_segment_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_buffer.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_segment.cpp"
)

# R2D-CLIP-SHAPE, F3 item (1) (GL-20): the one upload of a segment's payload, through send_to_buffer, against fake GL.
glintfx_add_test(clip_chain_upload_test)
add_dependencies(clip_chain_upload_test glintfx_gl_functions_generated)
target_include_directories(clip_chain_upload_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(clip_chain_upload_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
)

# R2D-CLIP-SHAPE, F3b5 (GL-20): the binding of the clip block run by run, against fake GL functions.
glintfx_add_test(clip_chain_binding_test)
add_dependencies(clip_chain_binding_test glintfx_gl_functions_generated)
target_include_directories(clip_chain_binding_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(clip_chain_binding_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape.cpp"
)

# R2D-CLIP-SHAPE F3: the clip shapes in the draw loop, read as the order of the GL calls of the frame output against a
# table of FAKE GL functions. No window, no driver.
glintfx_add_test(gl_frame_output_clip_test)
add_dependencies(gl_frame_output_clip_test glintfx_gl_functions_generated)
target_include_directories(gl_frame_output_clip_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/render"
    "${PROJECT_BINARY_DIR}/generated/render"
)
target_sources(gl_frame_output_clip_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_frame_output.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/vertex_stream.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/embedded_program.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_state_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/gl_stencil_contract.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/shadow_group.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/prior_gl_errors.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/srgb_encoding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_batch.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/quad_vertices.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/piece_list.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/triangle_store.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/draw_order.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_report_tally.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/frame_2d_report.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_stack.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_rect.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_buffer.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_block_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_shape_glsl.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_segment.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_upload.cpp"
    "${PROJECT_SOURCE_DIR}/src/draw2d/clip_chain_binding.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/heap_c.cpp"
)
target_compile_definitions(gl_frame_output_clip_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)

# Label ferramenta_ci: a test of a CI or repository tool. In a subset run it executes only when a script changes
# (tools/ci/seletor.py, rotulos_fora), and it runs in one job each of Fedora, CachyOS and Windows (ci.yml, FORA; GL-04).
# A self-test that needs the compiler or the binary tools of the system, or that guards how the framework behaves, builds,
# installs or is consumed, does not take it and runs on every system. In doubt, leave it out. fonte_git_lock_selftest is
# registered by another change; the label reaches it here as soon as it exists.
# Label so_rodada_completa: only the complete run executes it.
# Label montagem_propria: the test configures and builds its own tree, from the source folder alone, and never reads the
# build of the leg. The static legs leave it out (ci.yml, FORA), since the shared legs run the same thing.
if(TEST fonte_git_lock_selftest)
    set_property(TEST fonte_git_lock_selftest APPEND PROPERTY LABELS ferramenta_ci)
endif()

# Keep this loop LAST: a test registered below it gets no ENVIRONMENT from it.
get_property(_glintfx_every_registered_test DIRECTORY PROPERTY TESTS)
foreach(_glintfx_test_name IN LISTS _glintfx_every_registered_test)
    set_property(TEST "${_glintfx_test_name}" APPEND PROPERTY ENVIRONMENT "PYTHONUNBUFFERED=1")
    # HOST-ALERT-GATE (13/10/2026): nenhum teste le a pasta de pacotes do
    # USUARIO (~/.local/lib/python3.*/site-packages). A biblioteca tem
    # dependencia zero, e um teste que importasse dali dependeria em silencio
    # do que esta instalado na maquina de quem roda; desligada aqui, uma
    # dependencia assim reprova em vez de passar so nesta maquina.
    set_property(TEST "${_glintfx_test_name}" APPEND PROPERTY ENVIRONMENT "PYTHONNOUSERSITE=1")
endforeach()
