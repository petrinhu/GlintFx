# SPDX-License-Identifier: AGPL-3.0-or-later
#
# src/image/CMakeLists.txt
#
# IMG-PNG-CHUNKS (TODO.md; GODS_LAWS.md GL-19, GL-17): the pure PNG chunk walk of image/png_info.hpp.
# Pure core: it reads a std::span of bytes and never touches the operating system.

target_sources(glintfx_library PRIVATE
    png_frame.cpp
    png_ihdr.cpp
    png_order.cpp
    png_plte.cpp
    png_walk.cpp
    png_walk_apply.cpp
)
