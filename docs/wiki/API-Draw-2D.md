# API reference: Draw 2D

Filled rectangles and quadrilaterals, drawn into an OpenGL 3.3 core
context you already opened, gathered into as few draw calls (one instruction sent to the
graphics card each) as the order you asked for allows. Same public API on Linux and Windows, no
platform-specific code at the call site. The same renderer makes and draws
textures, pictures made from pixels your program holds in memory: see
[Textures](#textures).

Before reading this page, read [API Reference: Core](API-Core)'s "Error
handling" section and [API Reference: Graphics Context](API-Graphics-Context):
a renderer is opened over a `gltfx_gl_context`, and every fallible call
below returns the same `gltfx_rslt<T>` those pages already explain.

This page describes what a program can observe. For what has been measured
on each system, and what has not been proven equal yet, read
[draw2d-portability-matrix.md](https://github.com/petrinhu/GlintFx/blob/main/docs/draw2d-portability-matrix.md).

## A whole frame

```cpp
glintfx::gltfx_rslt<glintfx::gltfx_renderer_2d> opened =
    glintfx::gltfx_renderer_2d::open(context, glintfx::gltfx_renderer_2d_desc{});
if (opened.has_error()) { /* opened.err() says why */ }
glintfx::gltfx_renderer_2d renderer = std::move(opened.value());

renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});   // clears to opaque black
renderer.fill_rect({{40, 40}, {80, 80}}, {1.0F, 0.0F, 0.0F, 1.0F});
renderer.fill_rect({{80, 80}, {80, 80}}, {0.0F, 0.0F, 1.0F, 1.0F},
                   glintfx::gltfx_draw_layer{1});        // painted on top
auto report = renderer.finish_frame();                   // does NOT present
auto presented = context.swap_buffers();                 // you present
if (presented.has_error()) { /* presented.err() says why */ }
```

A frame is `begin_frame()`, any number of `fill_rect()` and `fill_quad()`
calls, then `finish_frame()`. Drawing calls return nothing: a problem is
reported once, at the end of the frame, in the report.

## The renderer

[`renderer_2d.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/draw2d/renderer_2d.hpp):

| Name | Effect |
|---|---|
| `gltfx_renderer_2d::open(context, desc)` | Opens a renderer that draws into `context`. Returns the renderer or a `gltfx_err` (below). `context` must outlive the renderer. Moving the context handle while the renderer is alive is harmless. |
| `renderer.is_open()` | Whether the renderer holds its drawing state. False only for a renderer that was moved from. |
| `renderer.begin_frame(desc)` | Starts a frame: reads the size of the context's surface, clears it if `desc` asks for that, and opens the pixel-direct batch. Called while a frame is already open, it throws the open frame away, undrawn, and the next report counts it. |
| `renderer.begin_batch()` | Starts a batch with no transform: a world position is a pixel position. |
| `renderer.begin_batch(world_to_pixel)` | Starts a batch whose pieces are placed by a `gltfx_transform` (scale first, then rotation, then translation). Changing batch does not by itself cost a draw call. |
| `renderer.fill_rect(rect, color, layer)` | A filled axis-aligned rectangle. `layer` defaults to the default layer. |
| `renderer.fill_quad(corners, color, layer)` | A filled quadrilateral with four free corners, painted as two triangles. |
| `renderer.push_clip_rect(rect)`, `renderer.pop_clip()` | Limit drawing to a rectangle, and undo it: see [Clipping](#clipping). |
| `renderer.push_clip_shape(shape)` | A rounded, turned clip. From `v0.19.0.0` on: see [Clipping](#clipping). |
| `renderer.flush()` | A barrier: everything submitted so far is sent to the graphics card now, in its order. |
| `renderer.finish_frame()` | Ends the frame and returns its report. It does not present. |
| `renderer.last_frame_report()` | The report of the last `finish_frame()`, still readable when that call returned an error. |

`gltfx_renderer_2d_desc::reserve_pieces` is a hint, never a limit: roughly
how many pieces you expect in one frame, so the first frames do not grow
storage while you draw. Zero lets the renderer choose. Submitting more is
always allowed.

One renderer is used from one thread, the same thread its context is used
from. The renderer makes its own context current before it touches GL, so
a program with two windows never draws into the wrong one. Calling a
method on a renderer that was moved from is a precondition violation: a
debug build stops with a named message.

## Order: layers, then submission

Pieces are painted by layer, and on the same layer by the order you
submitted them, on every system. A lower layer is painted first, so a
higher layer lands on top. `gltfx_draw_layer{value}` is a strong type, so
a call site says what the number is. A piece drawn without a layer is on
layer zero.

The order does not cross `flush()`: a piece submitted after a flush is
painted over everything before it, whatever its layer.

## Coordinates, transform, precision

A piece is given in world space. With no transform a world position is a
pixel position, measured from the top left of the surface. With a
transform glintfx applies it in double precision, to world positions
that were never narrowed, and only the finished pixel positions become
single precision. The transform is applied when you submit the piece, so
changing batch afterwards moves nothing already submitted.

A camera looking at world point C, zoomed by Z, showing C at pixel P, with
no rotation, is `{.translation = P - Z * C, .rotation = {0}, .scale = {Z, Z}}`.
A y-up world is a negative y scale.

## Color

`gltfx_rgba` is linear light (brightness values that are proportional to
real light, unlike the encoded values a screen stores) with straight alpha.
Blending happens with premultiplied alpha (each color already multiplied by
its own transparency) inside glintfx, so a half-transparent edge never
grows a dark fringe. With the context option `srgb_framebuffer` on,
blending happens in linear light and the surface encodes the result. With
it off, the color is encoded to sRGB (the standard brightness encoding that
most screens and image files use) before blending, which is what most
2D libraries do, and the clear color is encoded the same way.

## Clipping

After `push_clip_rect(rect)`, drawing is painted only inside `rect`, until
the matching `pop_clip()`. The rectangle is in screen pixels of the surface,
never moved by the batch transform. Pushes nest, each one intersected with
the clip in force, up to 64 open at once. `begin_frame()` empties the stack.

**Since `v0.19.0.0`:** `push_clip_shape(shape)` is in that version and every one after it. It is
a clip with rounded corners and a turn, undone by the same `pop_clip()` and
counted in the same 64. `gltfx_clip_shape`
([`clip_shape.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/draw2d/clip_shape.hpp))
holds:

- `rect`: the rectangle, in screen pixels.
- `corners`: a radius pair for each corner, scaled down as CSS does when they
  do not fit a side. A zero radius on either axis makes a square corner.
- `turn`: an angle about the centre of the rectangle; positive is clockwise
  on the screen.
- `edge`: `smooth` (the default, a partly painted band one pixel wide) or
  `hard` (a pixel is painted when its centre is inside).

A refused push still pushes an empty clip, so `pop_clip()` stays balanced. A
shape is refused for a NaN, an infinity, a negative size or radius, a corner
radius above 65536 pixels after the scaling, or, when turned, a position or a
size above 2^21 pixels. The comment on the function in `renderer_2d.hpp`
gives the full rules and the limits of the smooth edge.

A refused clip call is not an error of the frame: see `clip_calls_refused`
in [The frame report](#the-frame-report). A shape clip
changes what GL is left with: see
[What the renderer leaves in GL](#what-the-renderer-leaves-in-gl).

## Textures

A texture is a picture kept on the graphics card, made from pixels your
program already holds in memory. The calls of this section are declared in
[`renderer_2d.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/draw2d/renderer_2d.hpp),
which also includes the headers of their types:
[`texture_2d.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/draw2d/texture_2d.hpp),
[`texture_2d_desc.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/draw2d/texture_2d_desc.hpp),
[`texture_region.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/draw2d/texture_region.hpp)
and [`image_view.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/core/image_view.hpp).

With `renderer` open as in [A whole frame](#a-whole-frame):

```cpp
// 2 x 2 pixels, 4 bytes each: sRGB color with straight alpha, as a PNG file stores it.
std::vector<std::byte> pixels(2 * 2 * 4);   // filled by your program
const glintfx::gltfx_image_view view{
    .pixels = pixels,
    .width = 2,
    .height = 2,
    .bytes_per_row = 2 * 4,
    .pixel_format = glintfx::gltfx_pixel_format::rgba8_srgb_straight};

glintfx::gltfx_rslt<glintfx::gltfx_texture_2d> made =
    renderer.create_texture(view, {.filter = glintfx::gltfx_texture_filter::nearest});
if (made.has_error()) { /* made.err() says why */ }
glintfx::gltfx_texture_2d texture = std::move(made.value());
// `pixels` can be freed now: the texture keeps its own copy.

const glintfx::gltfx_rect_texel whole{
    {0.0, 0.0},
    {static_cast<double>(texture.width()), static_cast<double>(texture.height())}};
renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
renderer.draw_texture(texture, {.region = {.source = whole}},
                      {{20.0, 20.0}, {128.0, 128.0}});   // the whole picture, 128 x 128
auto report = renderer.finish_frame();
```

Continuous integration does not build this snippet. It builds
[`examples/textures/textures.cpp`](https://github.com/petrinhu/GlintFx/blob/main/examples/textures/textures.cpp),
which makes its textures with `create_texture()` and draws them with
`draw_texture()`, `draw_texture_quad()`, `fill_textured_triangles()` and
`fill_indexed_textured_triangles()`.

### Making a texture

`renderer.create_texture(image, desc)` reads the pixels of `image` during the
call, converts them to the form a texture keeps (color already multiplied by
alpha in linear light, then sRGB-encoded) and keeps its own copy on the
graphics card. Once the
call returns, glintfx holds no pointer to your pixels: free or reuse them.
It returns the texture, or a `gltfx_err` (see [Errors](#errors)).

`image` is a `gltfx_image_view`, a view of pixels that stay yours:

| Field | Meaning |
|---|---|
| `pixels` | The bytes, four per pixel (red, green, blue, alpha), row after row: at least `height` x `bytes_per_row` of them. |
| `width`, `height` | The size in pixels. Zero is refused. |
| `bytes_per_row` | From the first byte of one row to the first byte of the next. It may be larger than `width` x 4 (padded rows), never smaller. |
| `pixel_format` | How to read the bytes, below. Its default, `unspecified`, is refused: always write it. |

| `pixel_format` | The bytes hold |
|---|---|
| `rgba8_srgb_straight` | sRGB-encoded color, the way a PNG file or a camera stores it, with straight alpha (not multiplied into the color). |
| `rgba8_srgb_premultiplied` | sRGB-encoded color, already multiplied by alpha in that encoding. |
| `rgba8_linear_straight` | Color in linear light, as in `gltfx_rgba`, with straight alpha. |
| `rgba8_linear_premultiplied` | Color in linear light, already multiplied by alpha. |

`desc` is a `gltfx_texture_2d_desc`, decided once, when the texture is made:

| Field | Default | Meaning |
|---|---|---|
| `filter` | `linear` | How a screen pixel is colored from the texels (the pixels of the texture). `nearest`: each screen pixel takes the color of one texel, never a blend, so edges stay sharp, for pixel art drawn at its own size. `linear`: each screen pixel blends the nearest texels. `pixel_art`: drawn larger than its size and aligned to the screen axes, each texel is a sharp block, and only a band at most one screen pixel wide blends at each seam between two texels; at its size or smaller, it is read as `linear`. |
| `mipmap_levels` | `0` | How many reduced levels (smaller copies, each half the size of the one above it) the texture has below its full size. Zero: none. A texture allows at most floor(log2(max(width, height))) of them, so a 256 x 1 texture allows 8 and a 1 x 1 texture none. `gltfx_all_mipmap_levels` asks for all of them; any other count above the limit is refused. glintfx computes the levels itself, in linear light. |
| `updatable` | `false` | Whether `update_texture()` may change the texture later (see [Changing a texture](#changing-a-texture)). |

With `linear`, the graphics card turns each texel into linear light before
it blends it with its neighbors, so an edge between two colors does not come
out darker than it should. OpenGL allows a driver to blend first; glintfx
treats that as a defect of the driver.

### The texture and its lifetime

`gltfx_texture_2d` is a handle you can move but not copy. `is_open()` says
whether it holds a texture (a handle moved from does not), `width()` and
`height()` give its size in texels, fixed at creation, and `kept_bytes()`
gives the bytes of texels glintfx keeps for it in its own memory (see
[Changing a texture](#changing-a-texture)).

A texture belongs to the renderer that made it, and to that renderer's
context:

- It must not outlive its renderer: destroying the renderer while a texture
  is alive is a precondition violation.
- A drawing call with a texture of another renderer is refused
  (`texture_other_renderer`).
- Destroying the texture while a frame is open does not send the batch: a
  piece already submitted still draws with it, in its layer order. glintfx
  releases the graphics object at `finish_frame()`, or, if the frame is
  abandoned, at the next `begin_frame()` or when the renderer is destroyed.
- Destroying it outside a frame releases it at once, after making the
  renderer's context current on the calling thread.
- If the release fails, the graphics object leaks. The destructor neither
  throws nor returns an error; the event `texture_release_failed` goes to
  the log sink.

### Changing a texture

`renderer.update_texture(texture, x, y, image)` writes `image` over the part
of the texture that starts at texel (x, y), and returns a `gltfx_rslt<void>`
(see [Errors](#errors)). Only a texture made with `updatable` can be changed.
The pixels are read only during the call, as `create_texture()` reads them.

- The call does not send the batch, and the texture is read when the batch
  is sent: pieces submitted earlier and not sent yet show the new content.
  To keep the old content in them, call `flush()` before the update.
- An image with no width or no height is an empty update: once the other
  refusals are ruled out, the call succeeds and does nothing.
- With reduced levels, the levels the change touches are computed again.
  For that, an updatable texture with reduced levels keeps a copy of every
  level in glintfx's memory, from its creation to its destruction: at least
  `width` x `height` x 4 bytes and less than twice that. `kept_bytes()` gives
  the exact count. Any other texture keeps none.

### Drawing with a texture

| Call | Draws |
|---|---|
| `renderer.draw_texture(texture, paint, rect, layer)` | A region of the texture, into an axis-aligned rectangle. |
| `renderer.draw_texture_quad(texture, paint, corners, layer)` | A region of the texture, into a quadrilateral with four free corners, read projectively: a straight line of the picture stays straight, even in a trapezoid. The top left of the region lands on `corners.top_left`, wherever that corner is on the screen. |
| `renderer.fill_textured_triangles(texture, vertices, layer)` | Triangles, three vertices at a time, each vertex with its own position, tint and texel coordinate. |
| `renderer.fill_indexed_textured_triangles(texture, vertices, indices, layer)` | The same, each three indices naming three vertices of the list. |

Positions are world positions, as for `fill_rect()`, and each call is one
piece of the frame report, however many triangles it holds. The triangle
calls read the texture affinely, triangle by triangle: two triangles that
make a trapezoid bend the picture along the edge they share, where
`draw_texture_quad()` keeps it straight.

`draw_texture()` and `draw_texture_quad()` paint with a `gltfx_texture_paint`:

- `region.source`: the part of the texture to draw, in texels, as a corner
  and a size. Texel (0, 0) is the top left corner of the texture, the outer
  corner of the first texel of the first row of the image it was made from;
  x grows along the row and y grows down. Texel coordinates have their own
  types (`gltfx_vec2_texel`, `gltfx_rect_texel`), so a world rectangle passed
  where a texel rectangle is expected does not compile. `source` has no
  useful default: left out, it is a rectangle of size zero at (0, 0). The
  whole texture is the corner (0, 0) with the size `width()` by `height()`,
  as in the snippet above.
- `region.mirror`: `none`, `flip_left_right`, `flip_top_bottom` or
  `flip_left_right_and_top_bottom`. The mirror is applied to the source, not
  to the rectangle.
- `tint`: a `gltfx_rgba` that multiplies the texture. Left out, it is opaque
  white, which leaves the texture as it is.

A `gltfx_textured_vertex_2d`, the vertex of the triangle calls, holds a
`position`, a `tint` (opaque white when left out) and a `texel` coordinate,
in texels, not as a fraction of the size: from 0 to the width and the height
of the texture, the edges included. The edges of a texel lie on whole
numbers, so the center of the first texel is (0.5, 0.5). A triangle is drawn
whatever the order of its vertices, clockwise or counterclockwise. The lists
are read only during the call, so you can reuse or free them as soon as it
returns. An empty call (no vertices, or no indices) does nothing and is not
a piece.

A refused call is not drawn. The frame report counts it once, under the
first reason that applies, in this order:

- `draw_texture()`: `not_a_number`, then `infinite` (a value of the
  rectangle, of the source or of the tint); `negative_size` (the rectangle or
  the source with a negative width or height); `unknown_option` (a mirror
  outside its list); `texture_not_open` (the handle holds no texture);
  `texture_other_renderer`; `region_out_of_range` (the source reaches outside
  the texture); `pixel_position_out_of_range` (the batch transform takes a
  corner out of the range the drawing program can scale, as for
  `fill_rect()`).
- `draw_texture_quad()`: the reasons of `draw_texture()`, in the same order,
  `negative_size` only for the source, and `degenerate_quad` just before
  `pixel_position_out_of_range`. `degenerate_quad` means the corners define no
  projective mapping (three of them on one line, which a quad of no area
  has, edges that cross, or a corner that points inward), or, in one rare
  case, that the diagonals cross so close to one corner, closer than about
  2^-64 of the diagonal's length, that a projective weight of the quad would
  reach 2^63.
- The triangle calls: `too_many_vertices` (more than 2^32 vertices);
  `count_not_multiple_of_three`; `index_out_of_range`; `not_a_number`, then
  `infinite` (a position, a tint or a texel coordinate); `texture_not_open`,
  then `texture_other_renderer`; `region_out_of_range` (a texel coordinate
  outside the texture: refused, never clamped nor repeated);
  `pixel_position_out_of_range`.

A textured piece is painted in the same order as every other piece, by layer
and then by submission: a change of texture never reorders. Each change of
the bound texture is a cost the frame report counts in `texture_switches`
(see [The frame report](#the-frame-report)).

### Other calls that take a texture

- `draw_nine_patch()` draws a frame cut from a region of a texture into a
  rectangle of any size: the corners stay whole, and the edges and the
  middle stretch or repeat
  ([`nine_patch.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/draw2d/nine_patch.hpp)).
- `draw_shadow_texture()` uses the alpha of a texture as the shape of a
  shadow (see `renderer_2d.hpp`).
- `draw_atlas_image()`, `draw_atlas_quad()`, `draw_atlas_nine_patch()`,
  `fill_atlas_triangles()` and `fill_indexed_atlas_triangles()` draw a
  picture of a texture atlas, named by the receipt `add_image()` returned
  (`draw_atlas_nine_patch()` cuts its frame from that picture): see
  [API Reference: Texture atlas](API-Texture-Atlas).

## The frame report

[`frame_2d_report.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/draw2d/frame_2d_report.hpp)
says what happened to the frame, counted. Every piece submitted while a
frame is open ends in exactly one of four places: drawn, refused,
dropped for lack of memory, or dropped because the graphics side failed.
The four counters add up to the pieces submitted.

| Field | Meaning |
|---|---|
| `pieces_submitted` | Pieces submitted while the frame was open. |
| `pieces_drawn` | Pieces that reached the graphics card. A piece with zero area is drawn: it covers no pixel. The exception is a quadrilateral of `draw_texture_quad()` or `draw_atlas_quad()`: with no area, it is refused as `degenerate_quad`. |
| `pieces_refused`, `first_refusal` | Pieces refused, for example for a value that is not a finite number or a rectangle with a negative width or height, and the token of the first reason. Each reason also has a counter of its own, such as `pieces_refused_region_out_of_range`, and those counters add up to `pieces_refused`. Not an error of the frame. |
| `pieces_dropped_out_of_memory` | Pieces dropped because the renderer could not get memory of its own. The frame then ends with an error. |
| `pieces_dropped_graphics_failure` | Pieces accepted that never reached the screen because the context could not be made current, or the card refused the frame's data. The frame then ends with an error. |
| `pieces_dropped_outside_frame` | Pieces submitted with no frame open, since the previous report. |
| `frames_abandoned` | Frames begun and never finished, since the previous report. |
| `batches`, `flushes` | How many times the transform changed, and how many barriers the frame had. |
| `draw_calls` | How many draw calls reached the graphics card. A flush whose data or drawing the card refuses counts none of its draw calls: its pieces count in `pieces_dropped_graphics_failure`, and the frame then ends with an error. Printed for you to measure, never promised as a number. |
| `texture_switches` | How many times the bound texture changed between two draw calls, a change to or from no texture included. The first draw call of every flush counts when it binds a texture, and a flush the card refuses counts none. A textured piece painted between two untextured ones costs two. Printed for you to measure, never promised as a number. |
| `clip_calls_refused`, `first_clip_refusal` | Clip calls refused, one count per call, and the token of the first reason. Not an error of the frame. |

## Errors

Nothing throws. Refusals are a `gltfx_err` whose `rejected_value()` is a
token, never a sentence.

`open()` can return:

| Code | Token | Meaning |
|---|---|---|
| `invalid_argument` | `context` | The context is not open. |
| `unsupported` | the GL function name | The driver lacks a function the renderer needs. |
| `platform_failure` | `vertex_shader`, `fragment_shader`, `program_link` | The driver refused glintfx's own drawing program. The driver's message goes to the log sink as the field `driver_log` of the event `draw2d_program_rejected`, never into the error. |
| `platform_failure` | `clip_block` (from `v0.19.0.0` on) | A drawing program of the clip shapes was built, but glintfx could not connect its uniform block to the uniform buffer. No message is logged for it. |
| `platform_failure` | `vertex_array_create` | The card did not give the renderer its vertex array or buffers. |
| `out_of_memory` | `vertex_array_create` or none | The room asked for could not be reserved, or the card itself ran out of memory while creating the renderer's objects. |

`finish_frame()` can return:

| Code | Token | Meaning |
|---|---|---|
| `out_of_memory` | none, or the step | Pieces were dropped for lack of memory, or the card itself ran out of memory (the GL error code is in `os_error_code()`). |
| `platform_failure` | `vertex_upload`, `index_upload`, `draw`, `clip_upload` (from `v0.19.0.0` on) | The card refused the frame's data. |
| `platform_failure` | the context's own | The context could not be made current. |
| `invalid_argument` | `frame` | No frame was open. |

When there is an error, the report is still there: read it with
`last_frame_report()`.

`create_texture()` can return, the first row that applies from the top:

| Code | Token | Meaning |
|---|---|---|
| `invalid_argument` | `width`, `height` | The image has no width or no height. |
| `invalid_argument` | `pixel_format` | The format is `unspecified`, or one this build does not know. |
| `invalid_argument` | `bytes_per_row`, `pixels` | `bytes_per_row` is smaller than `width` x 4, or `pixels` holds fewer than `height` x `bytes_per_row` bytes. |
| `invalid_argument` | `filter` | The filter is not a value of `gltfx_texture_filter`. |
| `invalid_argument` | `mipmap_levels` | More reduced levels than the size allows. |
| the context's own | the context's own | The context could not be made current. Nothing was touched. |
| `unsupported` | `width`, `height` | Larger than the graphics card allows. The limit is read from the card. |
| `out_of_memory` | `texture_create` | glintfx ran out of memory (`os_error_code()` is zero), or the card did (`os_error_code()` is the GL error code). |
| `platform_failure` | `texture_create` | The card refused the texture for another reason (`os_error_code()` is the GL error code). |

`update_texture()` can return, the first row that applies from the top:

| Code | Token | Meaning |
|---|---|---|
| `invalid_argument` | `texture` | The texture is not open, or belongs to another renderer. |
| `invalid_argument` | `updatable` | The texture was made without `updatable`. |
| `invalid_argument` | `pixel_format`, `bytes_per_row`, `pixels` | As for `create_texture()`. |
| `invalid_argument` | `rect` | The rectangle from (x, y), of the image's size, reaches past the texture. |
| the context's own | the context's own | The context could not be made current. Nothing was touched. |
| `out_of_memory` | `texture_update` | glintfx ran out of memory (`os_error_code()` is zero) and nothing was touched, or the card did (`os_error_code()` is the GL error code). After the card runs out of memory, OpenGL leaves its whole state undefined: make the texture again. |
| `platform_failure` | `texture_update` | The card refused the writing for another reason (`os_error_code()` is the GL error code). |

When the card refuses an update, glintfx puts its own memory back as it was
before the call, and what the rectangle holds on the card is unspecified
until an update that covers it succeeds.

## What the renderer leaves in GL

The renderer trusts no GL state when it draws: it sets everything it
depends on. After `flush()` and `finish_frame()` it leaves GL as follows,
and promises nothing else: no program, vertex array, buffer or texture
bound and texture unit zero active (the numbered slot a texture is attached to); blending on with premultiplied
factors and the add equation; polygon mode fill; depth, stencil, scissor
and face culling off; color mask fully on; rasterizer discard (a switch that stops shapes from being turned into pixels), color
logic op and alpha-to-coverage off; the draw framebuffer zero; the
viewport over the whole surface; and `GL_FRAMEBUFFER_SRGB` (the switch that makes the screen encode colors as sRGB) on exactly when
`srgb_framebuffer` is on. Call `flush()` before you call GL yourself in
the middle of a frame.

From `v0.19.0.0` on, with clip shapes: `open()` makes a uniform buffer and two
more drawing programs and leaves the generic `GL_UNIFORM_BUFFER` binding with
no buffer. A `flush()` or `finish_frame()` whose pieces used a shape also
leaves binding point 0 of `GL_UNIFORM_BUFFER`, and the generic binding, with
no buffer.

`create_texture()` and `update_texture()` also make the renderer's context
current before they touch GL. They set the pixel-unpack state (the settings
OpenGL reads pixels from memory with) to no unpack buffer, alignment 1, and
row length and skips zero, and leave it so, with no texture bound and
texture unit zero active.

## What this page does not promise

- A number of frames per second, of pieces per draw call, or of texture
  switches.
- How `pixel_art` reads a texture drawn rotated or projected.
- Drawing from more than one thread.
- Surviving the loss of the GPU context by the driver: OpenGL 3.3 without
  the robustness extension cannot detect it.
- A color brighter than white on an 8-bit surface: a value above one is
  clipped by the surface, not by the type.

## Related

- [API Reference: Draw 2D shapes](API-Draw-2D-Shapes): the filled and
  outlined shapes, the line caps and the curve smoothness.
- [API Reference: PNG images](API-PNG): decoding a PNG file into the pixels
  a texture is made from.
- [API Reference: Texture atlas](API-Texture-Atlas): many pictures in one
  texture, each drawn by the receipt it was given.
