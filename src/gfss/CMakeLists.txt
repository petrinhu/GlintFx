# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# src/gfss/CMakeLists.txt
#
# gfss layer (GODS_LAWS.md GL-19/GL-28): the gfss style-sheet
# tokenizer/parser track ("A trilha GFSS", TODO.md). Pure core, like
# core/ - no file here includes an OS header (tests/tools/
# check_layers.py's OS_HEADER_NEEDLES would reprove one that did;
# LAYERS-GATE-GFSS-GFUI, TODO.md, enumerates this directory in that
# gate too, same as core/).
#
# Single subject: the sources of this layer. Properties of the
# `glintfx_library` target stay in src/CMakeLists.txt; this file only
# adds sources to a target already created in the parent directory.

target_sources(glintfx_library PRIVATE
    token_kind.cpp
    lexical_rules.cpp
    tokenizer.cpp
    named_colors.cpp
    numeric_lexeme.cpp
    color_parse.cpp
    oklab.cpp
    escape_decode.cpp
    selector_parse.cpp
    anb_parse.cpp
    specificity.cpp
    value_kind.cpp
    value_parse.cpp
    keyword_kind.cpp
    property.cpp
    property_status.cpp
    interpolation_class.cpp
    declaration_split.cpp
    important_flag.cpp
    property_name_lookup.cpp
    declaration_value_check.cpp
    declaration_color_value.cpp
    declaration_parse.cpp
    declaration_list_parse.cpp
    shorthand_component_split.cpp
    shorthand_longhand_apply.cpp
    shorthand_four_sides.cpp
    shorthand_four_corners.cpp
    shorthand_axis_pair.cpp
    shorthand_border_parts.cpp
    shorthand_flex_flow.cpp
    shorthand_expand.cpp
    shorthand_reset_notice.cpp
    sheet_parse.cpp
    image_value_read.cpp
    value_blend.cpp
    color_interp.cpp
    value_interp.cpp
    value_pair_class.cpp
    value_list_interp.cpp
    keyword_length.cpp
)
