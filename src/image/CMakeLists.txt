# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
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
    png_colour_decide.cpp
    png_transparency.cpp
    png_text_keyword.cpp
    png_text_chunks.cpp
    png_phys.cpp
    png_colour_chunks.cpp
    png_background.cpp
    png_animation.cpp
    png_ancillary.cpp
    png_read_info.cpp
    png_read_color.cpp
    png_read_text.cpp
    png_read_refusal.cpp
    png_byte_count.cpp
    png_unfilter.cpp
    png_expand.cpp
    png_scratch.cpp
    png_idat_source.cpp
    png_inflate_map.cpp
    png_remember_chunk.cpp
    png_decode_geometry.cpp
    png_overlap.cpp
    png_decode_destination.cpp
    png_decode_rows.cpp
    png_decode_core.cpp
    png_decode_api.cpp
)
