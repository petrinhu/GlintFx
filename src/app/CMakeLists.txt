# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# src/app/CMakeLists.txt
#
# APP-RUN, parte 1: the application layer, on top of platform/ and
# draw2d/. Only the decision state and the two forwarding definitions are compiled here; the engine
# in app_run.hpp is header-only, a template over the ports, and nothing below this layer includes it
# (GODS_LAWS.md GL-19).
target_sources(glintfx_library PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/app_impl.cpp"
)
target_sources(glintfx_library PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/app_run_public.cpp"
)
target_sources(glintfx_library PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/app_run_main.cpp"
)
target_sources(glintfx_library PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/app_failure_report.cpp"
)
target_sources(glintfx_library PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/app_error_box.cpp"
)
