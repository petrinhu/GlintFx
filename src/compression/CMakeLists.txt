# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# src/compression/CMakeLists.txt
#
# IMG-INFLATE (TODO.md; GODS_LAWS.md GL-19, GL-17): the pure inflate of RFC 1951 and the zlib
# envelope of RFC 1950. Pure core: it never touches the operating system and reads its input only
# through the byte-source port of byte_source.hpp, resolved at compile time (concept, no virtual).

target_sources(glintfx_library PRIVATE
    huffman_decode.cpp
    inflate_block_header.cpp
    inflate_codes.cpp
    inflate_dynamic_header.cpp
    inflate_dynamic_tables.cpp
    inflate_emit.cpp
    inflate_begin.cpp
    zlib_envelope.cpp
    adler32.cpp
    crc32.cpp
)
