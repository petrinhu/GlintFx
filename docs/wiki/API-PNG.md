# API reference: PNG images

A **PNG** file is a common way to keep a picture: an image editor saves one,
and a game often ships its pictures as PNG files. The file keeps the picture
compressed, so a program must **decode** it, that is, turn it back into plain
pixels, before it can draw it.

glintfx decodes PNG files with its own code, written from scratch,
decompression included, so reading a PNG adds no dependency to your program.
The decoder gives you pixels. To draw them, you make a texture from them, as
for any other picture (see [Making a texture](API-Draw-2D#making-a-texture)
in [API Reference: Draw 2D](API-Draw-2D)).

**Status, as of 2026-12-05: new.** The PNG reader is new in `v0.8.0.0`, and no earlier
tag has it; [`CHANGELOG.md`](https://github.com/petrinhu/GlintFx/blob/main/CHANGELOG.md)
says which release brings it. The names on this page are the ones in the
public headers today. Interlaced PNG files are not decoded yet (see
[What is not decoded yet](#what-is-not-decoded-yet)).

## Words used on this page

- **Pixel**: one dot of a picture.
- **Decode**: turn the compressed bytes of a file back into plain pixels.
- **RGBA, 8 bits**: each pixel as four numbers from 0 to 255, in this order:
  red, green, blue and alpha. Alpha says how opaque the pixel is: 0 is fully
  transparent and 255 is fully opaque. That is four bytes per pixel.
- **Straight alpha**: the color is stored as it is, not already multiplied
  by alpha.
- **Bit depth**: how many bits the file uses for each number it stores: 1, 2,
  4, 8 or 16.
- **Color type**: how the file stores a pixel: as grey, as red, green and
  blue, or as a position in a palette. Grey, and red, green and blue, may
  also carry alpha.
- **Palette**: a list of colors kept in the file. Each pixel then stores only
  the position of its color in that list.
- **Chunk**: a PNG file is a list of chunks, each a named block of data.
  `IHDR` holds the size of the image, `PLTE` the palette, `IDAT` the
  compressed pixels, and `IEND` ends the file. Other chunks hold extras, such
  as transparency (`tRNS`), color information or text.
- **Interlaced** (also called Adam7): a way of storing the rows in seven
  passes, so that a rough picture can be shown before the whole file arrives.
- **Animated PNG** (also called APNG): a PNG file that holds an animation
  besides its ordinary image.
- **Texture**: a picture kept in the graphics card's memory, so the card can
  draw it.
- **Image view** (`gltfx_image_view`): a description of pixels you hold in
  memory: where they are, the size, the bytes of each row and the pixel
  format. It points to the pixels and copies nothing.
- **Row length** (`bytes_per_row`): the bytes from the start of one row of
  pixels to the start of the next. It may be longer than the pixels of a row
  need.
- **Working memory**: memory the decoder uses during the call, and does not
  need after it.
- **sRGB and linear light**: two ways of turning a stored number into
  brightness. Most pictures are sRGB, which follows the way the eye sees
  shades. In linear light, the number is proportional to the light itself.
- **Refusal**: the answer of a call that cannot do what you asked: a
  `gltfx_err` with a code and, most of the time, the name of what was wrong
  (see [API Reference: Core](API-Core)).
- **Header-only**: a function written whole in a header file, so it is
  compiled into your program, not into the framework.
- **Fuzzer**: a program that makes files automatically, a great many of them,
  and gives each one to the calls, looking for a file that makes a call do
  what it promises never to do, such as read outside the file. It can find
  such a file; it cannot prove that none exists.

## Where to read the exact rules

This page explains what each name does, from your side of the call. The exact
signatures, and the full list of refusals in the order they apply, live in
the headers.

- [`png_decode.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/image/png_decode.hpp):
  decoding into memory you give, and the bridge to a texture.
- [`png_decode_owned.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/image/png_decode_owned.hpp):
  decoding in one call, with the memory asked for on your side of the
  framework.
- [`png_info.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/image/png_info.hpp):
  what the file says about the image, the options and limits every call
  takes, and the refusals every call shares.
- [`png_color.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/image/png_color.hpp):
  what the file declares about its color.
- [`png_text.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/image/png_text.hpp):
  the text the file carries.
- [`examples/textures/textures.cpp`](https://github.com/petrinhu/GlintFx/blob/main/examples/textures/textures.cpp):
  a program that decodes a small PNG file and draws it next to other
  textures. Continuous integration builds it on every supported system. It
  reads the file with the experimental `gltfx_png_load_file()` (see
  [Reading the file from disk](#reading-the-file-from-disk)).

## A short example

This function makes a texture from a PNG file that your program already
holds in memory. `file` is the whole file, as bytes, however your program got
it: read from disk, taken out of an archive, or built into the program.
`renderer` is a 2D renderer that is already open (see
[API Reference: Draw 2D](API-Draw-2D)). Continuous integration does not
build this code; it builds the program in `examples/textures`.

```cpp
#include <cstddef>
#include <span>

#include <glintfx/core/err.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/image/png_decode.hpp>
#include <glintfx/image/png_decode_owned.hpp>

glintfx::gltfx_rslt<glintfx::gltfx_texture_2d>
texture_from_png(glintfx::gltfx_renderer_2d &renderer, std::span<const std::byte> file) {
    using texture_result = glintfx::gltfx_rslt<glintfx::gltfx_texture_2d>;

    // 1. Decode. The pixels come back in memory your program owns.
    auto decoded = glintfx::image::gltfx_png_decode_owned(
        file, glintfx::image::gltfx_png_output_format::rgba8);
    if (decoded.has_error()) {
        return texture_result::err(decoded.err()); // damaged, too large, interlaced...
    }
    const glintfx::image::gltfx_png_owned_image &image = decoded.value();

    // 2. Describe those pixels as an image view. Nothing is copied.
    auto view = glintfx::image::gltfx_png_texture_view(
        image.decoded, std::span<const std::byte>(image.pixels.get(), image.pixels_bytes));
    if (view.has_error()) {
        return texture_result::err(view.err());
    }

    // 3. Make the texture. NEAREST keeps each pixel a sharp square, for pixel art.
    return renderer.create_texture(view.value(),
                                   {.filter = glintfx::gltfx_texture_filter::nearest});
}
```

- **Step 1** asks for the memory of the pixels on your side of the framework.
  That memory is given back when `decoded` is destroyed, here at the end of
  the function. Above the limits (see [Options and limits](#options-and-limits))
  it asks for nothing: the image is refused first.
- **Step 2** copies nothing: the view points into `image.pixels`. It also
  carries the label that says how to read the color bytes (see
  [Color](#color)), and `create_texture()` reads them by that label.
- **Step 3** copies the pixels to the graphics card, so the decoded pixels
  may be given back as soon as `create_texture()` returns.

### Giving the memory yourself

`gltfx_png_decode_owned()` is a shortcut over two calls that you can also make
yourself, when you want to choose the memory: to reuse one block for many
images, or to write the pixels straight into memory you already have.

```cpp
using glintfx::image::gltfx_png_output_format;

// 1. Ask how much memory the image needs.
auto sizes = glintfx::image::gltfx_png_decode_sizes(file, gltfx_png_output_format::rgba8);
if (sizes.has_error()) { /* sizes.err() says why */ }

// 2. Give that memory, and decode into it.
std::vector<std::byte> pixels(sizes.value().min_pixels_bytes);
std::vector<std::byte> scratch(sizes.value().min_scratch_bytes);
const glintfx::image::gltfx_png_destination destination{
    .output_format = gltfx_png_output_format::rgba8,
    .pixels = pixels,
    .bytes_per_row = sizes.value().min_bytes_per_row,
    .scratch = scratch,
};
auto decoded = glintfx::image::gltfx_png_decode(file, destination);
if (decoded.has_error()) { /* decoded.err() says why */ }

// 3. The view for create_texture(), as in step 2 above.
auto view = glintfx::image::gltfx_png_texture_view(decoded.value(), pixels);
```

- The sizes `gltfx_png_decode_sizes()` returns are the smallest that
  `gltfx_png_decode()` accepts. More is accepted.
- `bytes_per_row` may be longer than `min_bytes_per_row`. The decoder writes
  only the first `min_bytes_per_row` bytes of each row and never touches the
  rest. The pixels then need `height` times `bytes_per_row` bytes.
- The working memory (`scratch`) may have any alignment, and must share no
  byte with the file or with the pixels. What it holds before and after the
  call means nothing, so one block can serve one decode after another. Take
  its size from `min_scratch_bytes` every time: it can change between
  versions of glintfx.
- No call of `png_decode.hpp` asks for memory when it succeeds.
- After a refusal, the pixels are not the image: rows may be partly written.

## What the decoder writes

Every PNG comes out as `rgba8`: four bytes per pixel, red, green, blue and
alpha, with straight alpha. The rows go from the top, each from the left, and
row `r` starts at byte `r` times `bytes_per_row`.

| The file stores | `rgba8` gets |
|---|---|
| Grey | Red, green and blue all take the grey value. |
| Red, green and blue | The values as stored. |
| A position in the palette | The color of that palette entry. |
| Alpha | The stored alpha. With no alpha in the file, 255, except where a `tRNS` chunk says otherwise (below). |
| 16-bit values | Rounded to 8 bits: floor(value x 255 / 65535 + 0.5). |
| 1-, 2- or 4-bit values | Scaled to 0 to 255 exactly: times 255, 85 or 17. |

The `tRNS` chunk gives transparency to an image without an alpha channel. In
an image with a palette, it gives each palette entry its alpha, and 255 to the
entries it does not reach. In a grey or a red, green and blue image, it names
one color: every pixel of exactly that color gets alpha 0, and keeps its
color.

The background color (`bKGD`) and the significant bits (`sBIT`) of a file
change no pixel. The image is never drawn over the background, and every
value is scaled from the full bit depth of the file.

## Color

glintfx never changes the color of a pixel: no gamma, no color profile and
no color conversion is applied. Each pixel is only expanded to `rgba8`. What
the file declares about its color becomes a label, in
`gltfx_png_decoded::pixel_format`:

- `rgba8_linear_straight` when the color chunk that decides declares linear
  light;
- `rgba8_srgb_straight` in every other case, a file that declares nothing
  included.

`gltfx_png_texture_view()` puts that label in the view. A file can declare its
color in more than one chunk. `gltfx_png_read_color()` tells you which one
decides, by the priority PNG sets (`cICP` first, then `iCCP`, then `sRGB`,
then `cHRM` and `gAMA` together), and what it declares:

| `interpretation` | Meaning |
|---|---|
| `srgb_assumed` | The file declares nothing about its color. glintfx reads it as sRGB. |
| `srgb_declared` | The file declares sRGB. |
| `linear_declared` | The file declares linear light. |
| `other_declared` | Anything else: an ICC color profile, another color space, or another gamma. Drawn as they are, the pixels may look wrong: convert them yourself, or refuse the file. |

An ICC color profile is handed over as the file stores it, still compressed:
glintfx never opens it.

## Reading without decoding

These calls read what a file says without decoding a pixel:

- `gltfx_png_read_info(file)` returns a `gltfx_png_info`: the width and
  height, the bit depth, the color type, whether the image is interlaced,
  whether it is animated and how many frames it declares, the background
  color and the physical size of a pixel when the file has them, and counters
  of the extra chunks the reader dropped or did not read. If your program needs
  every chunk intact, refuse the file when one of those counters is not zero.
- `gltfx_png_read_color(file)` returns the color declarations described in
  [Color](#color).
- `gltfx_png_read_text(file, out)` writes the text chunks (`tEXt`, `zTXt` and
  `iTXt`) as the file stores them: compressed text stays compressed, and
  Latin-1 text stays Latin-1. Call it once with an empty `out` to learn how
  many there are, give an `out` that long, and call it again. The texts point
  into `file`, so keep `file` alive while you read them. If you decompress a
  text, cap the size of the result: a few compressed bytes can expand to a
  very large text.

None of them asks for memory when it succeeds. A success does not promise
that the decode succeeds, because only `gltfx_png_decode()` reads the
compressed pixels. For example, `gltfx_png_read_info()` answers for an
interlaced file, with `interlace` set to `adam7`, and the decode refuses it.

## Options and limits

Every call that reads a PNG takes a `gltfx_png_read_options` as its last
argument. You may leave it out, and get the defaults:

| Field | Default | Meaning |
|---|---|---|
| `max_width`, `max_height` | 2^24 (16777216) | The widest and the tallest image accepted, in pixels. |
| `max_pixels` | 2^28 (268435456, which is 16384 x 16384) | The most pixels in all, width times height. At four bytes per pixel, that is 1 GiB. |
| `verify_checksums` | `true` | Check the checksum of every chunk and of the compressed pixels. `false` is faster, and a damaged chunk is then read as it is. |

An image above a limit is refused as `limit_exceeded`, with `rejected_value()`
`"width"`, `"height"` or `"pixels"`, as soon as its size is read, before any
memory is asked for. The limits exist because a file of a few hundred bytes
can declare an enormous image, and within the limits the one-call forms ask
for all the memory the file declares. If your program reads files it does not
trust, set the limits to the largest image it expects.

`gltfx_png_decoded::zlib_checksum_checked` says whether the checksum of the
compressed pixels was really checked. It is `false` when `verify_checksums` is
`false`, and also when the compressed data goes on after the last row, because
the decoder stops at the last row. If you need that check, refuse the image
when it is `false`.

## Refusals

Every call returns a `gltfx_rslt` (see [API Reference: Core](API-Core)).
Whatever the file holds, each call ends in a success or in a refusal: it never
reads outside the file, and never writes outside the memory you give it. For
the calls of `png_decode.hpp`, `png_info.hpp`, `png_color.hpp` and
`png_text.hpp`, that is tested on many files, each cut short at every byte and
with its bytes replaced, but not on every file that could exist. A fuzzer,
`tests/fuzz/png_fuzz.cpp`, run by the `fuzz` job of the project's continuous
integration ([`ci.yml`](https://github.com/petrinhu/GlintFx/blob/main/.github/workflows/ci.yml)),
also feeds them files a machine makes: it changes the bytes of its seed files
automatically, and stops the process when a call breaks a rule. The two one-call
forms, `gltfx_png_decode_owned()` and `gltfx_png_load_file()`, decode through
those calls.

The codes you will meet most often:

| Code | `rejected_value()`, for example | What happened |
|---|---|---|
| `parse_failure` | `"signature"`, `"chunk_crc"`, `"image_data_truncated"`, `"zlib_checksum"` | The file is damaged, cut short, or breaks a rule of PNG. |
| `unsupported` | `"interlace_method"`, `"critical_chunk"` | The file is valid, but this version cannot read it: the image is interlaced, or it needs a chunk that glintfx does not know. |
| `limit_exceeded` | `"width"`, `"height"`, `"pixels"` | The image is larger than the limits (see [Options and limits](#options-and-limits)). |
| `invalid_argument` | `"output_format"`, `"bytes_per_row"`, `"pixels"`, `"scratch"` | An argument is wrong: an unknown output form, or memory that is too short, or that shares bytes with the file or with the other block. |
| `out_of_memory` | `"pixels"`, `"scratch"` | Only in the one-call forms: the memory could not be had. |

For a fault in the file, `byte_offset()` says where in the file it is. A
refusal of one of your arguments carries no position, and `byte_offset()`
then reads 0. The full lists, and the order in which the first refusal that
applies wins, are in the headers.

## What is not decoded yet

- **Interlaced images** (Adam7). `gltfx_png_decode_sizes()` and
  `gltfx_png_decode()` refuse them as `unsupported`, with `rejected_value()`
  `"interlace_method"`. `gltfx_png_read_info()` still reads them. If you make
  the PNG files yourself, save them without interlacing.
- **The frames of an animated PNG.** glintfx decodes only the ordinary image
  of the file. `gltfx_png_info::is_animated` tells you the file is animated,
  and `animation_frame_count` how many frames it declares.
- **Other output forms.** Every image comes out as 8-bit RGBA, so a 16-bit
  image loses its finest shades.
- **Other image formats.** Only PNG is decoded.

## Reading the file from disk

glintfx does not need to open your files: give it the bytes. If you want one
call that reads a file and decodes it, `gltfx_png_load_file()`, in
[`png_file.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/platform/asset/png_file.hpp),
does both, and every refusal it returns names the file in `path()`, as long
as there is memory to attach the name. It is
**experimental**: it may change, or be removed, in any later release, without
a `MAJOR` version change (see the [Home](Home) page). It reads the whole file
into memory first, whatever its size: the limits bound the pixels, never the
file.

On Windows, the path may be longer than 260 characters, in every release
from `0.17.0.0` on. `gltfx_png_load_file()` opens it with no setting in your
program (no `longPathAware` manifest) and none in the registry (no
`LongPathsEnabled` value). A relative path is resolved against the current
folder of your program at the moment of the call. What to know before you
rely on it, as of version `0.19.0.0`
([`file.hpp`](https://github.com/petrinhu/GlintFx/blob/v0.19.0.0/include/glintfx/platform/asset/file.hpp)
has the full rules):

- The limit is 32,767 UTF-16 units, counted together with the `\\?\`
  prefix that the framework adds. A character outside the Basic
  Multilingual Plane counts as two units. A longer path is refused with
  `io_failure`, and nothing is opened.
- The reads were tested on paths of a few hundred units. At the limit, only
  the refusal was tested.
- Windows lets your program stand in a current folder longer than 260
  characters only when both are set: the `longPathAware` manifest in your
  program and the `LongPathsEnabled` value of the system, which an
  administrator sets. Reading a relative path from such a folder was tested
  only with both set.
- The framework does not lift the file system's own limit on the length of
  one name.
- This call refuses a path to a network share (`\\server\share\...`) with
  `invalid_argument`.
- On Linux nothing changes: the path goes to the system as it is, with the
  system's own limit.

Two things changed on Windows in `0.19.0.0`. An ordinary file whose name
looks like an old device name, such as `COM1.txt` or `NUL.txt`, now gets the
`\\?\` prefix like any other file; from `0.17.0.0` to `0.18.0.0` it never
got it, so a long path to such a file could fail to open. And when a read
fails, `os_error_code()` now holds the Windows error code; before, it held a
C runtime `errno` value (a path above 32,767 characters gave `5`, not
`206`). The error code itself (`io_failure`, `not_found`,
`invalid_argument`) is the same in both versions.

## Threads

The calls that read a PNG keep no state between calls and share none. Several
may run at the same time on different threads, on the same file too, as long
as no two of them write into memory that overlaps.

## Cost

The work of a call is at most proportional to the bytes of the file plus the
bytes it writes, whatever the file holds. Compressed data that would expand
past the image is never decompressed.

## What this page does not promise

- A speed.
- That every damaged file that could exist is refused. The promise is tested
  on many damaged files, not on all of them.
- That the colors look right when the file declares a color space other
  than sRGB or linear light. glintfx does not convert color.
- That `include/glintfx/platform/asset/png_file.hpp` keeps its names. It is
  experimental.
- On Windows, in a Debug build that uses Microsoft's own C++ library with its
  iterator debugging on (the default of its Debug configuration): a refusal
  that runs out of memory while it builds its details can end the process.
  It is a known defect of glintfx, the same for every refusal that
  carries details.

## Related

- [API Reference: Draw 2D, Making a texture](API-Draw-2D#making-a-texture): the
  renderer, `create_texture()` and the calls that draw a texture.
- [API Reference: Texture atlas](API-Texture-Atlas): many pictures in one
  texture. `add_image()` takes the same `gltfx_image_view`.
- [API Reference: Core](API-Core): the error pattern every refusal follows.
- [Concepts](Concepts): the words used across this wiki.

---

Last reviewed: 2026-12-05, against the public headers under
`include/glintfx/image/` and `include/glintfx/platform/asset/png_file.hpp` as
they stood that day.
Owner: the glintfx maintainers. To report an inaccuracy, open an
[issue](https://github.com/petrinhu/GlintFx/issues).
