# SPDX-License-Identifier: AGPL-3.0-or-later
#
# src/core/CMakeLists.txt
#
# Core layer (GODS_LAWS.md GL-19): pure types and values (today, the
# runtime version) that know nothing about the operating system. No
# file here includes an OS header or a header from a layer above; the
# gate in tests/tools/check_layers.py reproves the violation instead
# of trusting the discipline of whoever writes the code.
#
# Single subject: the sources of this layer. Properties of the
# `glintfx_library` target stay in src/CMakeLists.txt; this file only
# adds sources to a target already created in the parent directory.

target_sources(glintfx_library PRIVATE version.cpp err_code.cpp err.cpp color.cpp time.cpp
                                       vec2.cpp angle.cpp mat3.cpp interpolate.cpp fixed_step.cpp)

# CORE-LOG (TODO.md W5, GODS_LAWS.md GL-19): the structured-log sink
# track lives in its own log/ subfolder of this same core layer (no
# add_subdirectory() - a single visible CMake unit stays simplest for
# a handful of files, same shape err_code.cpp/err.cpp already share
# with the files right above), never its own top-level layer.
target_sources(glintfx_library PRIVATE log/severity.cpp log/event.cpp log/sink.cpp)

# RNG-PCG32 (TODO.md W9-D, GL-19): the PCG-XSH-RR 64/32 generator of core/rng.hpp lives in its own
# rng/ subfolder of this core layer, the same shape as log/ above (no add_subdirectory()).
target_sources(glintfx_library PRIVATE rng/pcg32.cpp)

# RNG-XOSHIRO (TODO.md W9-D, GL-19): SplitMix64 (also the seed derivation), xoshiro256** and its
# internal all-zero guard, each in its own file of the same rng/ subfolder (GL-17).
target_sources(glintfx_library PRIVATE rng/splitmix64.cpp rng/xoshiro256ss.cpp rng/xoshiro_state.cpp)

# RNG-DIST (TODO.md W9-D, GL-17): the distributions and their two internal atoms (the high half of a
# 64x64 product, and the unit floats from bits).
target_sources(glintfx_library PRIVATE rng/distributions.cpp rng/mul_hi64.cpp rng/unit_from_bits.cpp)

# R2D-SPRITE-SHADE, H1 (docs/auditoria-api-sprite-shade.md, section 2): the shadow of an upright
# piece, by a directional and by a point light, as a quadrilateral (projected_shadow.hpp); the
# refusals by name live in their own atom, projected_shadow_validation.cpp (GODS_LAWS.md GL-17).
target_sources(glintfx_library PRIVATE projected_shadow.cpp projected_shadow_validation.cpp)

# R2D-SPRITE-SHADE, H4 (docs/auditoria-api-sprite-shade.md, section 2.1): the light that point lights
# put on ground vertices (light_tint.hpp); the refusals by name live in their own atom,
# light_tint_validation.cpp (GODS_LAWS.md GL-17).
target_sources(glintfx_library PRIVATE light_tint.cpp light_tint_validation.cpp)

# ANIM-EASING (core/easing.hpp, TODO.md): easing curves, a pure function from progress in time
# to progress in value. The curves are split by subject: the public entry and its guards (easing.cpp),
# the named constructors (easing_named.cpp), the checked ones (easing_construct.cpp) and their refusals
# (easing_validation.cpp), the dispatch by kind (easing_dispatch.cpp), the cubic-bezier solver and its
# extension (easing_bezier*.cpp), steps() (easing_steps.cpp) and the Penner families (easing_penner_*.cpp),
# whose choice by kind is one table (easing_penner_dispatch.cpp).
target_sources(glintfx_library PRIVATE easing.cpp easing_named.cpp easing_construct.cpp
                                       easing_validation.cpp easing_dispatch.cpp easing_bezier.cpp
                                       easing_bezier_extension.cpp easing_steps.cpp
                                       easing_penner_poly.cpp easing_penner_trig.cpp
                                       easing_penner_bounce.cpp easing_penner_dispatch.cpp)

# R2D-TEXTURE (core/atlas_allocator.hpp): the atlas allocator. The public handle
# (atlas_allocator.cpp) forwards to its interior (atlas_allocator_impl.cpp), which carries each
# call out on three atoms: the shelves and free runs (atlas_geometry.cpp), the numbers of the cells
# (atlas_slots.cpp) and the refusals by name (atlas_request_check.cpp) (GODS_LAWS.md GL-17).
target_sources(glintfx_library PRIVATE atlas_allocator.cpp atlas_allocator_impl.cpp
                                       atlas_geometry.cpp atlas_slots.cpp atlas_request_check.cpp heap_c.cpp)

# APP-MAIN 1 (w9 plan, criterion 10): the pure atoms that carry the program's arguments as UTF-8.
# Both touch no operating-system header (GL-19), so they build on every platform.
target_sources(glintfx_library PRIVATE argument_list.cpp utf16_to_utf8.cpp)
