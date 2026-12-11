# SPDX-License-Identifier: AGPL-3.0-or-later
#
# src/app/CMakeLists.txt
#
# APP-RUN, parte 1 (.trabalho/w9/framework/plano.md): the application layer, on top of platform/ and
# draw2d/. Only the decision state and the two forwarding definitions are compiled here; the engine
# in app_run.hpp is header-only, a template over the ports, and nothing below this layer includes it
# (GODS_LAWS.md GL-19).
target_sources(glintfx_library PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/app_impl.cpp"
)
