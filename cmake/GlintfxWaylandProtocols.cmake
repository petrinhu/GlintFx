# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# GlintfxWaylandProtocols.cmake
#
# Single subject: turns the SYSTEM xdg-shell.xml (GODS_LAWS.md GL-07:
# never vendored, located on the machine that builds glintfx via
# pkg-config) into a C client binding via wayland-scanner, and wires
# it PRIVATE into a glintfx target. Nothing in this file decides what
# uses the binding at runtime (that is src/platform/wayland/, born in a
# later fatia) - this module only knows how to GENERATE and ATTACH it.
#
# Included only under if(UNIX) (root CMakeLists.txt, GODS_LAWS.md GL-05:
# Wayland is a Linux-only surface); the two find calls below would
# simply fail on a platform with no libwayland-client/wayland-scanner,
# which is correct there, not a bug to guard against here.

# No IMPORTED_TARGET (measured live, static-mode consume_test):
# target_link_libraries(glintfx_library PRIVATE PkgConfig::x) leaks the
# imported target's NAME into glintfx's exported INTERFACE_LINK_LIBRARIES
# the moment BUILD_SHARED_LIBS=OFF - CMake propagates a STATIC library's
# PRIVATE link dependencies to consumers by design (a .a has no linker
# step of its own to resolve them at build time, so the consumer's own
# link line has to carry them) - and a consumer that never called
# pkg_check_modules(... IMPORTED_TARGET wayland-client) itself has no
# target named PkgConfig::GlintfxWaylandClient to satisfy that
# reference: `cmake --build` on the installed package failed outright
# with "The link interface of target glintfx::glintfx contains
# PkgConfig::GlintfxWaylandClient but the target was not found." Using
# the plain _LIBRARIES/_INCLUDE_DIRS/_LIBRARY_DIRS variables below
# instead means the propagated entry is the bare linker token
# "wayland-client" (-lwayland-client), which any consumer's linker
# resolves via ordinary system search paths - no second pkg-config call
# required on their side, shared or static.
find_package(PkgConfig REQUIRED)
pkg_check_modules(GlintfxWaylandClient REQUIRED wayland-client)

find_program(GLINTFX_WAYLAND_SCANNER_EXE wayland-scanner REQUIRED)

# Single directory the generated .h/.c pair for every protocol lands
# in. PRIVATE by construction (GODS_LAWS.md GL-19: the public surface
# does not move) - nothing under this directory is ever added to
# glintfx's own include dirs or installed; only the specific targets
# that call glintfx_add_wayland_xdg_shell_binding() below, or a test
# that explicitly asks for this exact path, ever see it.
set(GLINTFX_GENERATED_WAYLAND_DIR "${PROJECT_BINARY_DIR}/generated/wayland")

# Resolves the xdg-shell.xml this build's OWN machine ships inside its
# wayland-protocols package. A function, not inline code at include()
# time, so a second protocol added in a later fatia can reuse the same
# resolution pattern instead of duplicating the pkg-config call.
function(glintfx_locate_xdg_shell_protocol_xml out_var)
    execute_process(
        COMMAND "${PKG_CONFIG_EXECUTABLE}" --variable=pkgdatadir wayland-protocols
        OUTPUT_VARIABLE wayland_protocols_pkgdatadir
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE pkg_config_result
    )
    if(NOT pkg_config_result EQUAL 0)
        message(FATAL_ERROR
            "GlintfxWaylandProtocols: pkg-config could not resolve wayland-protocols' pkgdatadir")
    endif()

    set(xml_path "${wayland_protocols_pkgdatadir}/stable/xdg-shell/xdg-shell.xml")
    if(NOT EXISTS "${xml_path}")
        message(FATAL_ERROR
            "GlintfxWaylandProtocols: xdg-shell.xml not found at ${xml_path} "
            "(wayland-protocols installed, but this stable protocol is missing)")
    endif()

    set("${out_var}" "${xml_path}" PARENT_SCOPE)
endfunction()

# GENERAL: runs wayland-scanner twice over ANY protocol XML - client-header (the
# C declarations) and private-code (the C definitions, kept internal, as GL-07's own
# scanner recommends). base_name is the file stem with hyphens, as in "xdg-shell"
# or "fake-input"; the outputs are <base_name>-client-protocol.h and
# <base_name>-protocol.c in GLINTFX_GENERATED_WAYLAND_DIR, and the target is
# glintfx_wayland_<base_name with underscores>_binding. Idempotent per base_name:
# the commands and the target are declared only the first time.
function(glintfx_generate_wayland_protocol base_name protocol_xml)
    string(REPLACE "-" "_" target_stem "${base_name}")
    set(binding_target "glintfx_wayland_${target_stem}_binding")
    if(TARGET ${binding_target})
        return()
    endif()

    file(MAKE_DIRECTORY "${GLINTFX_GENERATED_WAYLAND_DIR}")
    set(generated_header "${GLINTFX_GENERATED_WAYLAND_DIR}/${base_name}-client-protocol.h")
    set(generated_source "${GLINTFX_GENERATED_WAYLAND_DIR}/${base_name}-protocol.c")

    add_custom_command(
        OUTPUT "${generated_header}"
        COMMAND "${GLINTFX_WAYLAND_SCANNER_EXE}" client-header "${protocol_xml}" "${generated_header}"
        DEPENDS "${protocol_xml}"
        COMMENT "wayland-scanner: ${base_name} client-header"
        VERBATIM
    )
    add_custom_command(
        OUTPUT "${generated_source}"
        COMMAND "${GLINTFX_WAYLAND_SCANNER_EXE}" private-code "${protocol_xml}" "${generated_source}"
        DEPENDS "${protocol_xml}"
        COMMENT "wayland-scanner: ${base_name} private-code"
        VERBATIM
    )

    # LANGUAGE C: the generated .c is fed to the C compiler, never the C++ one
    # (GODS_LAWS.md GL-03). It is generated, not glintfx code, so GL-20 does not apply.
    set_source_files_properties("${generated_source}" PROPERTIES
        LANGUAGE C
        GENERATED ON
    )
    set_source_files_properties("${generated_header}" PROPERTIES GENERATED ON)

    # A named target, so any target that needs the binding to exist before it compiles
    # can add_dependencies() on one name.
    add_custom_target(${binding_target}
        DEPENDS "${generated_header}" "${generated_source}"
    )

    set(GLINTFX_WAYLAND_PROTOCOL_SOURCE_${target_stem} "${generated_source}" CACHE INTERNAL
        "Path of the generated private-code .c file for ${base_name}")
endfunction()

# GENERAL attach: generates the binding for protocol_xml and wires it PRIVATE into
# `target` - the generated .c is one of its sources, the generated directory is a
# PRIVATE include dir, and wayland-client is linked PRIVATE through the plain
# pkg-config variables (see the comment above pkg_check_modules()).
function(glintfx_add_wayland_protocol target base_name protocol_xml)
    glintfx_generate_wayland_protocol("${base_name}" "${protocol_xml}")

    string(REPLACE "-" "_" target_stem "${base_name}")
    add_dependencies(${target} glintfx_wayland_${target_stem}_binding)
    target_sources(${target} PRIVATE "${GLINTFX_WAYLAND_PROTOCOL_SOURCE_${target_stem}}")
    target_include_directories(${target} PRIVATE
        "${GLINTFX_GENERATED_WAYLAND_DIR}"
        ${GlintfxWaylandClient_INCLUDE_DIRS}
    )
    target_link_directories(${target} PRIVATE ${GlintfxWaylandClient_LIBRARY_DIRS})
    target_link_libraries(${target} PRIVATE ${GlintfxWaylandClient_LIBRARIES})
    target_compile_options(${target} PRIVATE ${GlintfxWaylandClient_CFLAGS_OTHER})
endfunction()

# The xdg-shell binding: the same outputs and target as before this module grew the
# general functions above (checked byte for byte against the previous generation).
function(glintfx_generate_xdg_shell_binding)
    glintfx_locate_xdg_shell_protocol_xml(xdg_shell_xml)
    glintfx_generate_wayland_protocol(xdg-shell "${xdg_shell_xml}")
    set(GLINTFX_XDG_SHELL_GENERATED_SOURCE "${GLINTFX_WAYLAND_PROTOCOL_SOURCE_xdg_shell}" CACHE INTERNAL
        "Path of the generated xdg-shell private-code .c file")
endfunction()

# Attaches the xdg-shell binding to `target` as PRIVATE. Same wiring as before.
function(glintfx_add_wayland_xdg_shell_binding target)
    glintfx_locate_xdg_shell_protocol_xml(xdg_shell_xml)
    glintfx_add_wayland_protocol(${target} xdg-shell "${xdg_shell_xml}")
endfunction()

# WL-POINTER atom 11 (ordem-wl-entrada.md section 2.2): the cursor-shape variant is chosen by
# the XML this build machine has. With cursor-shape-v1.xml and a tablet XML (stable
# tablet-v2.xml, else unstable tablet-unstable-v2.xml: both define zwp_tablet_tool_v2, which
# the cursor-shape binding refers to), both bindings are generated and attached, and the
# protocol variant is compiled. Without them, or with GLINTFX_FORCE_CURSOR_SHAPE_ABSENT, the
# absent variant is compiled and nothing is generated. This function never looks at a
# compile-time #if: the choice is made here, once, per target.
option(GLINTFX_FORCE_CURSOR_SHAPE_ABSENT
    "Compile the cursor-shape absent variant even when the protocol XML exists" OFF)

# Sets, in the caller's scope, GLINTFX_CURSOR_SHAPE_SOURCE (the .cpp to add to the target)
# and GLINTFX_CURSOR_SHAPE_COMPILED (1 or 0), and defines the latter on `target`.
function(glintfx_select_cursor_shape target)
    execute_process(
        COMMAND "${PKG_CONFIG_EXECUTABLE}" --variable=pkgdatadir wayland-protocols
        OUTPUT_VARIABLE wayland_protocols_pkgdatadir
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE pkg_config_result
    )
    if(NOT pkg_config_result EQUAL 0)
        message(FATAL_ERROR
            "GlintfxWaylandProtocols: pkg-config could not resolve wayland-protocols' pkgdatadir")
    endif()

    set(cursor_xml "${wayland_protocols_pkgdatadir}/staging/cursor-shape/cursor-shape-v1.xml")
    set(tablet_xml "${wayland_protocols_pkgdatadir}/stable/tablet/tablet-v2.xml")
    if(NOT EXISTS "${tablet_xml}")
        set(tablet_xml "${wayland_protocols_pkgdatadir}/unstable/tablet/tablet-unstable-v2.xml")
    endif()

    if(GLINTFX_FORCE_CURSOR_SHAPE_ABSENT OR NOT EXISTS "${cursor_xml}" OR NOT EXISTS "${tablet_xml}")
        set(compiled 0)
        set(source "${PROJECT_SOURCE_DIR}/src/platform/wayland/cursor_shape_absent.cpp")
    else()
        glintfx_add_wayland_protocol(${target} tablet-v2 "${tablet_xml}")
        glintfx_add_wayland_protocol(${target} cursor-shape-v1 "${cursor_xml}")
        set(compiled 1)
        set(source "${PROJECT_SOURCE_DIR}/src/platform/wayland/cursor_shape_protocol.cpp")
    endif()

    target_compile_definitions(${target} PRIVATE GLINTFX_CURSOR_SHAPE_COMPILED=${compiled})
    set(GLINTFX_CURSOR_SHAPE_SOURCE "${source}" PARENT_SCOPE)
    set(GLINTFX_CURSOR_SHAPE_COMPILED "${compiled}" PARENT_SCOPE)
endfunction()
