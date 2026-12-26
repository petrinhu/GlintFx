# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# src/draw2d/CMakeLists.txt
#
# R2D-BATCH (docs/plano-w7d.md sec. 4.3, D-W7D-14): the 2D drawing layer, ABOVE platform/gl (GODS_LAWS.md
# GL-19: src/draw2d/ includes NOTHING of src/platform/ but the ONE header of the closed list,
# platform/gl/gl_context_access.hpp, which renderer_2d_facade.cpp alone uses, and never a header of the operating system). Every
# file here is a pure atom over plain data, or talks to GL only through the already loaded
# gl_function_table of src/render/, so all of it compiles on all five systems.
#
# The generated loader header (gl_functions.hpp) and gl_abi.hpp reach these translation units through
# the include directories src/render/CMakeLists.txt already gives glintfx_library.

target_sources(glintfx_library PRIVATE
    quad_vertices.cpp
    draw_order.cpp
    triangle_batch.cpp
    shadow_group.cpp
    frame_report_tally.cpp
    piece_refusal.cpp
    embedded_program.cpp
    gl_state_contract.cpp
    gl_stencil_contract.cpp
    vertex_stream.cpp
    prior_gl_errors.cpp
    own_gl_errors.cpp
    piece_list.cpp
    triangle_store.cpp
    gl_load_refusal.cpp
    srgb_encoding.cpp
    pixel_premultiply.cpp
    texture_request_check.cpp
    mipmap_reduce.cpp
    frame_2d_report.cpp
    gl_frame_output.cpp
    renderer_2d_impl.cpp
    renderer_2d_impl_clip.cpp
    renderer_2d_impl_polygon.cpp
    polygon_call_check.cpp
    renderer_2d_impl_textures.cpp
    texture_reader_check.cpp
    textured_quad_corners.cpp
    renderer_2d_facade.cpp
    renderer_2d_background.cpp
    image_resolution.cpp
    renderer_2d_impl_image_resolver.cpp
    renderer_2d_facade_image_resolver.cpp
    texture_upload.cpp
    texture_zero_fill.cpp
    texture_release.cpp
    texture_release_queue.cpp
    texture_2d_facade.cpp
    renderer_2d_facade_textures.cpp
    renderer_2d_facade_nine_patch.cpp
    projective_quad.cpp
    exact_cross.cpp
    filtered_cross.cpp
    texture_region_uv.cpp
    texture_region_check.cpp
    texture_sampling.cpp
    mipmap_chain.cpp
    kept_texels.cpp
    texture_update_check.cpp
    texture_update.cpp
    texture_update_kept.cpp
    atlas_cell.cpp
    atlas_extrude.cpp
    texture_atlas_impl.cpp
    texture_atlas_cells.cpp
    texture_atlas_facade.cpp
    renderer_2d_facade_atlas.cpp
    triangle_list_check.cpp
    polygon_edges.cpp
    polygon_pair.cpp
    polygon_cross_point.cpp
    polygon_piece.cpp
    polygon_rebuild.cpp
    polygon_crossings.cpp
    polygon_winding.cpp
    polygon_boundary.cpp
    polygon_boundary_state.cpp
    polygon_boundary_group.cpp
    polygon_boundary_emit.cpp
    polygon_corners.cpp
    polygon_corner_view.cpp
    polygon_corner_order.cpp
    polygon_monotone.cpp
    polygon_monotone_regions.cpp
    monotone_triangles.cpp
    polygon_triangulation.cpp
    crossing_order.cpp
    sweep_event_queue.cpp
    sweep_status_tree.cpp
    sweep_side.cpp
    sweep_wave.cpp
    sweep_wave_order.cpp
    sweep_wave_band.cpp
    sweep_wave_pairs.cpp
    renderer_2d_facade_shapes.cpp
    triangle_pixel_vertices.cpp
    arc_segments.cpp
    stroke_join_geometry.cpp
    stroke_line_check.cpp
    stroke_path_check.cpp
    stroke_geometry.cpp
    convex_inset.cpp
    convex_fringe.cpp
    fan_indices.cpp
    stroke_line_pixels.cpp
    stroke_rect_check.cpp
    stroke_rect_geometry.cpp
    stroke_rect_pixels.cpp
    arc_parameters.cpp
    ellipse_check.cpp
    ellipse_frame.cpp
    ellipse_triangles.cpp
    ellipse_outline.cpp
    ellipse_pixels.cpp
    renderer_2d_impl_ellipses.cpp
    renderer_2d_impl_shadows.cpp
    renderer_2d_facade_shadows.cpp
    renderer_2d_facade_clip.cpp
    surface_stencil.cpp
    nine_patch_geometry.cpp
    nine_patch_tiles.cpp
    nine_patch_check.cpp
    renderer_2d_impl_nine_patch.cpp
    clip_rect.cpp
    clip_stack.cpp
    clip_shape.cpp
    clip_shape_buffer.cpp
    clip_block_binding.cpp
    clip_chain_segment.cpp
    clip_chain_upload.cpp
    clip_chain_binding.cpp
    clip_shape_glsl.cpp
)

target_include_directories(glintfx_library PRIVATE "${PROJECT_SOURCE_DIR}/src")
