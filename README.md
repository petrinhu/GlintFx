# glintfx

> A 2D framework for C++23, built from scratch with zero dependencies beyond the standard library and the operating system's own APIs.

[![CI](https://github.com/petrinhu/GlintFx/actions/workflows/ci.yml/badge.svg)](https://github.com/petrinhu/GlintFx/actions/workflows/ci.yml)
[![License: AGPL-3.0-or-later](https://img.shields.io/badge/license-AGPL--3.0--or--later-blue.svg)](LICENSE)

## What glintfx is

glintfx is a **2D framework**, not a library: it runs the main loop of your game or app and calls your code from it. The next section explains what that means. The goal is that a consumer gets window creation, the main loop, 2D rendering, input, gamepad, audio, fonts, asset loading, and 2D math from glintfx, and writes only their own game or app logic. Not all of these exist yet: "Status" below lists what does.

glintfx is public, on GitHub, under **AGPL-3.0-or-later**, with an additional permission for Valve's Steamworks SDK. See [License](#license) for what this means for a program built on glintfx. It is written for a consumer base that is open and not known in advance, not for any single project. Every API, packaging, and versioning decision is made with that unknown consumer in mind.

## glintfx is a framework, not a library

A **library** is code that your program calls when it wants to. Your program keeps the main loop and decides what happens next.

A **framework** turns this around: it runs the main loop and calls your code at points that it defines. This is called *inversion of control*.

glintfx is a framework. Your program hands control to glintfx with one call, `run()`. From then on, glintfx runs every frame: it handles what the system sends to the window, such as a request to close it, measures how much time passed, decides whether the frame should be drawn, and shows the drawn frame on the screen. In every frame it calls `on_frame`, a function of yours for the logic of your game or app, and, when the frame is to be drawn, `on_render`, a function of yours that draws it. `run()` returns when the window is asked to close or when `on_frame` returns `false`. If something fails, `run()` returns the error.

Two limits apply:

- **glintfx is not a finished game.** It has no game rules, no editor and no content of its own. Your program brings those.
- **A program that already has its own main loop**, such as a larger engine that embeds glintfx, can drive each frame itself with `step()` and `present()` instead of `run()`. This is the advanced path, described in the wiki's [API Reference: Main Loop](https://github.com/petrinhu/GlintFx/wiki/API-Main-Loop). It does not change what glintfx is.

### What your program does not write

Because glintfx runs the main loop, your program leaves out the code that a program built on a library has to write around the logic of its game or app. Each part below says what your program does not write, and what glintfx does in its place.

- **The main loop.** Your program has no loop that repeats once per frame until the window closes. glintfx repeats the frame inside `run()`, and ends the repetition for you: when the window is asked to close, when `on_frame` returns `false`, or when something fails, and then `run()` returns the error.
- **Reading the system's events while the frames run.** Your program does not ask the operating system, frame after frame, what happened to the window. Before it calls your code in each frame, glintfx takes in what the system sent: a key press, a mouse move, a request to close the window. It hands your program each input event once, in the order it arrived, through `on_event`, and keeps the state of the keys and the mouse ready in `gltfx_window::input()`. One exception: during long work on the thread that runs glintfx, such as loading many files before `run()`, your program calls the display's `pump_events()` now and then, about as often as it would draw a frame. This matters because a program that reads nothing for some seconds is shown as not responding on Windows, and on Linux the compositor can close its connection: with a fast mouse, a fraction of a second can be enough. The header `glintfx/platform/window/display.hpp` explains this in full.
- **Timing each frame.** Your program does not read a clock to learn how long the last frame took. glintfx reads a monotonic clock, one that never goes back, and hands `on_frame` the time since the previous frame as `tick.elapsed`: zero in the first frame, never negative, and never more than a quarter of a second (`k_gltfx_max_frame_elapsed`), so a long pause, such as a stop in the debugger, does not make your objects jump. glintfx also keeps to a frame-rate cap when you set one on the graphics context, and while the window is minimized, it sleeps between frames instead of keeping the processor busy.
- **Deciding when to draw, and putting the image on the screen.** Your program does not decide whether a frame is to be drawn, and does not write the call that swaps the buffers, which is what puts a finished image on the screen. glintfx calls `on_render` only when the frame is to be drawn, and stops calling it while the window is minimized. After `on_render` returns, glintfx presents the image.
- **Closing the window and the graphics context.** Your program does not write the code that closes the pieces it opens before it calls `run()`: the display, the window, the graphics context, the 2D renderer and the loop. glintfx closes each piece when its variable goes out of scope, so any `return` from `main()` closes every piece opened before it, including the early `return` after a failed `open()`. Each piece after the display is opened from one or more of the pieces before it, so its variable is declared after theirs, and C++ destroys local variables in the reverse order of their declaration: the loop closes first and the display last, and every piece closes before the pieces it was opened from.

What stays in your program is the game or app itself: its state, the rules that change it in `on_frame`, what `on_render` draws, and what each event means. Your program also writes its own `main()`, which opens the five pieces, each with its own `open()` and its own error check, and then calls `run()` once, as the program in the next section shows. A fixed time step stays yours as well: glintfx does not run one on its own, and inside `on_frame`, `gltfx_fixed_step` (`glintfx/core/fixed_step.hpp`) counts how many steps of a fixed size are due.

### What a glintfx program does today

Before it calls `run()`, your program opens five pieces through glintfx, in this order: the display (the connection to the system that shows windows), the window, the graphics context (OpenGL 3.3), the 2D renderer and the loop. Each `open()` returns either the open piece or an error, and your program checks which of the two it got.

The program below is complete. It opens a window, moves a green square across it for about five seconds, and ends. Closing the window ends it too.

```cpp
#include <glintfx/core/color.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_desc.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/renderer_2d_desc.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/loop/loop_bind.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

// Your game. glintfx calls these two functions; your own code never does.
struct game {
    glintfx::gltfx_renderer_2d &renderer;
    double square_x = 20.0;
    bool draw_failed = false;

    // Once in every frame, first. Returning false ends run().
    bool on_frame(const glintfx::gltfx_frame_tick &tick) noexcept {
        const double seconds = static_cast<double>(tick.elapsed.nanoseconds) / 1e9;
        square_x += 120.0 * seconds; // 120 pixels per second
        return !draw_failed && square_x < 588.0;
    }

    // When the frame is to be drawn. glintfx shows it on the screen after this returns.
    void on_render(const glintfx::gltfx_frame_tick & /*tick*/) noexcept {
        renderer.begin_frame(glintfx::gltfx_frame_2d_desc{
            .clear_color = glintfx::gltfx_rgba{.red = 0.2F, .green = 0.2F, .blue = 0.2F, .alpha = 1.0F}});
        renderer.fill_rect({{square_x, 400.0}, {32.0, 32.0}}, {0.0F, 1.0F, 0.0F, 1.0F}, {0});
        draw_failed = renderer.finish_frame().has_error();
    }
};

int main() {
    // Today your program opens five pieces through glintfx, in this order.
    auto display = glintfx::gltfx_display::open();
    if (display.has_error()) {
        return 1;
    }
    auto window = glintfx::gltfx_window::open(display.value(),
                                              {.title = "My game",
                                               .application_id = "org.example.my_game",
                                               .logical_size = {.width = 640, .height = 480}});
    if (window.has_error()) {
        return 1;
    }
    auto context = glintfx::gltfx_gl_context::open(window.value(), glintfx::gltfx_gl_context_desc{});
    if (context.has_error()) {
        return 1;
    }
    auto renderer =
        glintfx::gltfx_renderer_2d::open(context.value(), glintfx::gltfx_renderer_2d_desc{});
    if (renderer.has_error()) {
        return 1;
    }
    auto loop = glintfx::gltfx_loop::open(display.value(), window.value(), context.value());
    if (loop.has_error()) {
        return 1;
    }

    // Then glintfx takes over: it runs every frame and calls your game.
    game my_game{.renderer = renderer.value()};
    const auto ran = loop.value().run(
        glintfx::gltfx_bind_loop_callbacks<&game::on_frame, &game::on_render>(my_game));
    return ran.has_error() ? 1 : 0;
}
```

[`examples/first_window/`](examples/first_window/) is a longer version of this program, with more comments.

### How to organize your game objects

glintfx does not include an entity-component system (ECS), on purpose. How a game stores and updates its objects depends on the game, so that choice stays with you. Keep your game's data in your own code, for example in plain structs that `on_frame` updates and `on_render` draws. If your game needs an ECS, bring one of your choice and call it from those two functions. glintfx is not tested with any ECS.

Having no ECS does not make glintfx a library: glintfx still runs the main loop and calls your code.

## Status: pre-1.0, under active construction

This section states what actually exists in the source tree today, not what is planned. Planned scope (window, rendering, input, a style engine, a map format, and more) is real and tracked, but is **not** built yet unless listed below as "implemented."

**Implemented and tested today** (measured against the source tree on 2026-09-10, check `ls src/` and `ls include/glintfx/` yourself: this list rots the moment new code lands):

- **`glintfx::version`**: glintfx's own version, exposed as a value type with four components (see "Versioning" below).
- **`glintfx::gltfx_err` / `glintfx::gltfx_rslt<T>`**: glintfx's public error-handling types. Every fallible public function returns `gltfx_rslt<T>`; no exceptions cross the public API. Full contract: [`docs/api-conventions.md`](docs/api-conventions.md).
- **`glintfx::gltfx_rgba` / `glintfx::gltfx_rgba8`**: a frozen-layout color value type - four 32-bit floats (`red`, `green`, `blue`, `alpha`), alpha inside, straight (never premultiplied). The numbers are **linear light**, not the display-encoded value a monitor receives: this is a deliberate choice (see the header comment in `include/glintfx/core/color.hpp`), because it is the only convention under which adding two lights together gives a physically correct result, and it lets a future bloom or `oklch()` value go brighter than white without being clipped at birth. `gltfx_rgba8` is the display's own 8-bit-per-channel format, used only at the boundary with the outside world (a texture byte, a parsed color, a GPU vertex attribute). `gltfx_rgba_from_srgb8()` and `gltfx_rgba_to_srgb8()` round-trip between the two, and `gltfx_rgba_premultiplied()` computes the transient premultiplied form one interpolation needs. Parsing color text (`#rrggbb`, `rgb()`, `oklch()`, and the CSS named colors) is out of scope here; it belongs to the style-sheet track (`gfss`).
- **`glintfx::gltfx_display` / `glintfx::gltfx_window`** (`include/glintfx/platform/window/`): a real, working connection to the display server and a real, visible window opened on top of it, on both Linux (Wayland) and Windows (Win32), through the exact same public API on both. A consumer can open a display, open a window against it, read its size two different ways (window-system units and framebuffer pixels, because a HiDPI screen makes those two numbers different), read whether it is active, maximized, fullscreen or suspended (on Windows, `fullscreen` always reads `false` today), change its title, and pump the system's own events once per frame. Exactly which of these effects are proven identical on both platforms today, and which are still only measured, is tracked line by line in [`docs/window-portability-matrix.md`](docs/window-portability-matrix.md); read that table, not this paragraph, for the current, precise answer. Drawing into that window takes a graphics context (next item) and, for shapes, the 2D renderer (below).
- **`glintfx::gltfx_input`** (`include/glintfx/platform/input/`): the keyboard and the mouse of a window, with the same public API on Linux and Windows. `gltfx_window::input()` says which keys and buttons are down, how many times each one was pressed, where the mouse is and how far the wheel turned, and lists every event in order; the loop can also hand your program one event at a time (`on_event`). A key is a place on the keyboard, not the letter printed on it. There is no typed text and no gamepad input yet. A walkthrough is in the repository's wiki folder: [API Reference: Input](docs/wiki/API-Input.md).
- **`glintfx::gltfx_gl_context`** (`include/glintfx/platform/gl/context.hpp`): the public shape of an OpenGL 3.3 core graphics context opened over a window is frozen, and the platform-independent decision logic behind it (option validation, the GPU-kind vocabulary, the graphics-option table) is built and tested without needing a real GPU. Both platform adapters that actually ask the operating system for a real, live context have landed (`src/platform/wayland/egl_context_adapter.cpp` for Wayland/EGL, `src/platform/win32/wgl_context_adapter.cpp` for Win32/WGL), and are exercised for real, through the public API alone, on both systems, by `tests/parity/gl_context_parity_test.cpp`. That does not mean every effect is proven identical: [`docs/gl-loop-portability-matrix.md`](docs/gl-loop-portability-matrix.md) states, row by row, exactly which effects that test asserts equal on both platforms, which it only measures and prints without asserting, and which nothing exercises yet - read it, not this paragraph, for the current, precise answer. Since `v0.6.0.0`, a context can also suggest a graphics preset (power saving, balanced or performance) for the machine it runs on, and applies one only when you ask; see the wiki's [API Reference: Graphics Context](https://github.com/petrinhu/GlintFx/wiki/API-Graphics-Context).
- **`glintfx::gltfx_loop`** (`include/glintfx/platform/loop/loop.hpp`): a main loop with one public API, identical on Linux and Windows. A consumer opens a loop over a display, window and graphics context, and hands it control with one call, `run()`, which pumps events, ticks time, calls back into the consumer's own code and presents, until the system asks to close or the consumer says to stop. A consumer that already has its own loop, such as a game engine that embeds glintfx, can instead drive each frame with `step()` and `present()`: this is the advanced path, and it does not change what glintfx is (see "glintfx is a framework, not a library" above). The callbacks a consumer hands the loop are a plain `noexcept` function pointer plus an opaque context, never `std::function`: the compiler refuses one that is not declared `noexcept`, at the line where a consumer assigns it, and refuses a malformed set of callbacks by name before the loop ever calls one. The context a callback closes over can be **borrowed** (the consumer keeps owning it) or **handed to the loop** (the loop destroys it exactly once, on every path out) - the consumer picks which, by which call they make; see [`docs/api-conventions.md`](docs/api-conventions.md) R10 for the full four-layer contract, including what none of the four layers can do for a consumer. What is proven, live, through the boundary of the packaged glintfx binary (`tests/parity/loop_parity_test.cpp`, `tests/loop_hidden_test.cpp`) now spans both systems: inside a real container against a real Wayland compositor on Linux, and as a server-executed `ctest` target on Windows since 15/09/2026 (`gh run view 34975391524`) - and what is only measured, or still a declared absence (a real graphics board and vsync locked to a real monitor, occlusion by another window, focus loss), is tracked line by line in [`docs/gl-loop-portability-matrix.md`](docs/gl-loop-portability-matrix.md); read that table, not this paragraph, for the current, precise answer, including the handful of promises a real run has proven on one system and not yet the other.
- **`glintfx::gltfx_renderer_2d`** (`include/glintfx/draw2d/`): 2D drawing into a graphics context. It was first released in `v0.6.0.0`, with filled rectangles and quadrilaterals, and it now also draws other shapes, textures and shadows. A frame is `begin_frame()`, any number of drawing calls, then `finish_frame()`, which hands back one report of anything refused or failed, so one bad piece never stops the rest of the frame. Pieces are gathered into as few draw calls as the order you asked for allows, and a draw layer says which piece paints over which. Besides rectangles and quadrilaterals, the shapes are filled polygons, concave or with holes, which glintfx splits into triangles itself; triangles with a colour per corner; lines with flat, square or rounded ends; rectangle outlines, centered on the edge, inside it or outside it; and filled or outlined ellipses and circles. Textures are drawn too, from images handed in as bytes (`create_texture()`, see `examples/textures/`): into a rectangle, into a free quadrilateral that keeps the straight lines of the image straight, as triangles, or as a nine-part frame whose corners stay whole while its edges and middle stretch, or repeat in tiles, to fill a rectangle of any size. One nine-part frame is one piece, whatever the number of its tiles: a nine-part frame that would need more than 65536 tiles is refused whole and counted in the report; the other pieces are still drawn. You choose the filter of a texture (`nearest`, `linear` or `pixel_art`) and whether it has reduced levels (mipmaps), and a texture made updatable can be changed in place (`update_texture()`). A texture atlas (`glintfx::gltfx_texture_atlas`, `include/glintfx/draw2d/texture_atlas.hpp`) keeps many images in one texture, each in a cell whose margin copies the image's own edge, so a sample at the edge of an image reads its own colour, never a neighbouring image's. Each image added to the atlas gets a receipt, and the renderer draws the image by its receipt into a rectangle, a free quadrilateral, triangles or a nine-part frame; a receipt that is no longer current is refused and counted in the report, never drawn. Shadows darken what is already drawn under them, in the shape of a quadrilateral or of the silhouette of a texture (`fill_shadow()`, `draw_shadow_texture()`). Drawing can be clipped to a rectangle (`push_clip_rect()`, `pop_clip()`); a rounded and turned clip (`push_clip_shape()`) is not yet released. Text is not drawn yet. For filled rectangles and quadrilaterals, what is proven on Linux and on Windows is in [`docs/draw2d-portability-matrix.md`](docs/draw2d-portability-matrix.md), row by row; that table does not describe the other calls yet, and the comment above each of them in `renderer_2d.hpp` says what it promises. Walkthroughs are on the wiki's [API Reference: Draw 2D](https://github.com/petrinhu/GlintFx/wiki/API-Draw-2D) and, in the repository's wiki folder, [API Reference: Draw 2D shapes](docs/wiki/API-Draw-2D-Shapes.md) and [API Reference: Texture atlas](docs/wiki/API-Texture-Atlas.md).
- **Reading PNG files** (`include/glintfx/image/`), new in `v0.8.0.0`: glintfx decodes a PNG file that is already in memory into 8-bit RGBA pixels, with its own decoder, decompression included, so reading a PNG adds no dependency. `gltfx_png_decode_sizes()` says how much memory the image needs, and `gltfx_png_decode()` writes the image into memory you give it: glintfx itself asks for no memory when a call succeeds. `gltfx_png_decode_owned()` asks for that memory from code compiled into your program, never from inside the glintfx binary, and decodes in one call, and `gltfx_png_texture_view()` hands the pixels to `create_texture()` without copying them. Every colour type and bit depth that PNG allows is decoded, as long as the image is not interlaced (see "Not implemented yet" below). The colour is never converted: no gamma and no colour profile is applied, and `gltfx_png_read_color()` says what the file declares, so you can convert the pixels yourself or refuse the file. `gltfx_png_read_info()` and `gltfx_png_read_text()` read what a file declares (its size, bit depth and colour type, and the text it carries) without decoding a pixel. Whatever the file holds, each call ends in a success or in a refusal that names what is wrong (the headers say exactly what is promised, and how much of it is tested), and a file that declares an image larger than the limits you set, by default 2^28 pixels in all (16384 x 16384), is refused before any memory is asked for. A walkthrough is on the wiki's [API Reference: PNG images](https://github.com/petrinhu/GlintFx/wiki/API-PNG).
- **Reading the standard input** (`include/glintfx/platform/io/stdin_bytes.hpp`, experimental, see below; not yet in a tagged release): `glintfx::io::gltfx_read_stdin_bytes()` returns the whole standard input of the process in binary, up to a ceiling of 512 MiB by default, on Linux and Windows. Its header says what it refuses and what is lost when it fails.

**Not implemented yet:** drawing text, typed text, gamepad input, audio, font rendering, decoding font and sound files, and the map format. For images, only PNG files are decoded, and not all of them yet: an interlaced (Adam7) PNG is refused by name, and of an animated PNG only the static image is decoded, never its animation frames. A style-sheet tokenizer, a property registry (both experimental, see below) and a selector-matching engine for a future style and layout engine exist (see [`docs/node-view-and-matching.md`](docs/node-view-and-matching.md) for the one part of that engine that is a public contract today), but nothing in glintfx applies a style or lays anything out yet. There is no working demo application yet. If you need any of the above today, glintfx is not ready for you. Watch [`TODO.md`](TODO.md) (in Portuguese, the maintainer's working language) for progress, or run `git tag --list 'v*' --sort=-v:refname` against a clone for what has been marked so far.

**Experimental:** four installed parts of the public headers are marked experimental. One is reading a whole file into memory (`include/glintfx/platform/asset/file.hpp`), which reports a missing or unreadable file as an error. Another, built on it, reads a PNG file from disk and decodes it in one call (`include/glintfx/platform/asset/png_file.hpp`); decoding a PNG you already hold in memory is not experimental. The third reads the whole standard input in binary (`include/glintfx/platform/io/stdin_bytes.hpp`). The fourth is the style-sheet pieces under `include/glintfx/gfss/`: the token and tokenizer types, the value and keyword types, and the property registry. Experimental means you can use them, but they are outside the compatibility contracts described in "Versioning and compatibility" below: their functions and types may change, or be removed, in any later release, without a `MAJOR` bump. One promise in `gfss/property.hpp` stays in force all the same: a numeric property identity that has already been published keeps its meaning. Each of those headers says this at its top.

**Several versions have been tagged; the most recent at the time of writing is `v0.19.1.0`, cut 02/01/2027.** To see all of them, newest first, run `git tag --list 'v*' --sort=-v:refname` against a clone, or open the repository's [Tags page](https://github.com/petrinhu/GlintFx/tags). None of them is accompanied by a formal GitHub Release: there is no entry on the repository's releases page for any tag (checked directly against the repository, not assumed from this file), so each tag's own annotated message, together with [`CHANGELOG.md`](CHANGELOG.md), is the authoritative description of what it marks and what it does not guarantee. There is still no ABI (the compiled binary interface that programs link against) or file-format compatibility guarantee across a `MAJOR` bump before `1.0.0.0`; see "Versioning" below for exactly what that means, and "Pinning a version" below for what a consumer can do with a tag today.

## Supported platforms

Five targets are tested today, each with its own entry in continuous integration: a green build on one does not imply another is supported. A code change is tested on Fedora and CachyOS, and compiled on Windows, before it is merged; the full Windows, Ubuntu and Arch runs happen on `main`, after the merge.

| Platform | Role |
|---|---|
| **Fedora** | Primary target. Tracked via `fedora:latest` in CI since 27/08/2026 (previously pinned to `fedora:44`) - measured that day to be the same version, 44, as the maintainer's own machine, so CI still fails whenever it would; the pin was lifted so it keeps matching automatically as the maintainer upgrades, instead of needing someone to bump a fixed version by hand. |
| Ubuntu | Portability target. Tracked via `ubuntu:latest` in CI since 27/08/2026 (previously pinned to `ubuntu:24.04`); see `PACKAGING.md`'s "CMake version requirement" section for what that means if you specifically target Ubuntu 24.04. |
| Arch Linux | Portability target. |
| CachyOS | Portability target, **not** covered by the Arch job (different toolchain, repositories, and default flags). A green Arch build does not mean CachyOS is supported. |
| Windows | Portability target. Has its own platform layer now (`src/platform/win32/`, see "Status" above for exactly what it does and does not do yet), and is no longer a build-only target: license header coverage, public-header hygiene, static analysis (`clang-tidy` against `src/platform/win32/`), a dedicated AddressSanitizer run, and inspection of the real compiled binary's own imports and exports all run against it in CI, the same as the Linux targets. |

Every target above is built and tested in continuous integration as 64-bit x86 only (`x86_64` on Linux, `x64` on Windows); no 32-bit build is tested.

On Linux, glintfx targets **Wayland only**. There is no X11 backend and none is planned: a session running X11 is not a supported target, by design, not by omission.

**Planned, not yet tested.** The maintainer has decided to extend support to more Linux distributions: Debian, Linux Mint, Manjaro, openSUSE Tumbleweed, Pop!_OS, Rocky Linux, Ubuntu 24, and Zorin OS. None of them has its own CI job yet, so **none of them is supported today**. Each one becomes supported only when its own job is green, under the same rule as the table above, and the exact version of each is fixed when that job is written. Some of them ship a default compiler older than the C++23 floor below; for those, the CI job will bring its own compiler. Progress is tracked in [`TODO.md`](TODO.md) under `PLATFORMS-ASTRO-PARITY` (in Portuguese).

The shared library (the default) is built and tested on every platform above, and the static library on Fedora and Windows - the compiled artifact's name follows each platform's own convention, not one fixed pair of names: `libglintfx.so`/`libglintfx.a` on Linux, `glintfx.dll` (plus its `glintfx.lib` import library) for the shared build and `glintfx.lib` for the static build on Windows.

## Design principles that shape the public API

These are load-bearing decisions, not style preferences. They are why the API looks the way it does:

- **Zero dependencies.** Nothing beyond the C++23 standard library and the operating system's own API (Win32, Wayland, OpenGL, and so on). No third-party package manager, no vendored library. Image decoding (PNG, today), font rasterization, the GL loader, audio mixing, and gamepad decoding are all written in-house, or will be when they arrive: "Status" above says which of them exist today.
- **The public surface is opaque.** glintfx is built as a shared library by default, so any public class with a visible layout becomes part of the ABI contract. Stateful public types hide their implementation behind an opaque handle or PIMPL; only plain value types (like `version` and `gltfx_rgba`) expose a stable, visible layout on purpose.
- **No exception crosses the public API.** Internally, exceptions are allowed; every fallible public function returns `glintfx::gltfx_rslt<T>` instead. See [`docs/api-conventions.md`](docs/api-conventions.md) for the full rationale and the tests that prove it. The callbacks you hand the main loop must be declared `noexcept`; the compiler refuses one that is not, at the line where you assign it - see R10 in that same document for what that does and does not protect you from.
- **OpenGL 3.3 core**, on every supported platform.

## How to consume glintfx

There are three ways to bring glintfx into your own project, and they behave differently. Read [`PACKAGING.md`](PACKAGING.md) for the full reference: what gets installed, supported install layouts, static linking, and what each claim is tested against.

1. **Install it** (via CMake's `install()`, then `find_package(glintfx)` or `pkg-config`), the way a distro package or a system-wide install would.
2. **Embed it by source**, with CMake's `add_subdirectory()` or `FetchContent`, without installing anything.
3. **Package it**, as a distro package (RPM `.spec`, Debian `debian/rules`, an Arch `PKGBUILD`, and so on). `PACKAGING.md` is written for packagers specifically, and every layout claim it makes is backed by an automated test, not just prose.

**A complete consumer program** lives in [`examples/first_window/`](examples/first_window/): it opens a window, its GL context and the 2D renderer, and hands control to glintfx's loop with `run()`, using only the public API. [`examples/shapes/`](examples/shapes/) draws, side by side, shapes the 2D renderer fills or outlines with a plain colour: a filled rectangle, a quadrilateral, a triangle with a colour per corner and a hexagon of triangles named by index, rectangle outlines grown centered, inside and outside, lines with flat, square and rounded caps, the unit of a thickness under a zoom, a filled circle and the outline of a turned ellipse, and the same circle at two curve distances. Drawing with a texture is not in it: [`examples/textures/`](examples/textures/) draws images made from bytes in memory with the four textured calls, a rectangle, a free quadrilateral read projectively and triangles with and without indices, and shows the nearest and the linear filter, reduced levels, a transparent image with no pale fringe, a tint, a mirror, two pixel formats of one grey, and the same image from a plain texture and from an atlas; one more image in it comes from a PNG file, read from disk and decoded by glintfx. [`examples/sprite_shadows/`](examples/sprite_shadows/) shows the shadows of standing pieces under one sun: the shadow of a piece projected on the ground as long as the piece is tall, two shadows that cover each other and still darken the ground once, a piece drawn after the shadows and not darkened by them, and the shadow of an image that takes the shape of the image. Each example's `CMakeLists.txt` is the one a consumer writes: configure `examples/` on its own with `CMAKE_PREFIX_PATH` pointing at an installed glintfx, and `find_package(glintfx)` does the rest. The test `examples_consume_installed_test` builds every example exactly that way, on every supported system. Inside the glintfx tree, the examples build by default when glintfx is the top-level project (`GLINTFX_BUILD_EXAMPLES`), and never when glintfx is embedded.

## Building from source and running the tests

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build -LE host --output-on-failure
```

`-LE host` leaves out `host_alert_gate_test`, a Linux test that can fail because of the setup of your computer. CI skips it too.

Or, with CMake presets (`CMakePresets.json`), pick a mode by name: `cmake --preset release-shared` (a Release build of the shared library, which is the default kind of library), `release-static`, `debug` or `release-werror`, then `cmake --build build-<name>`.

**On Ubuntu**, if your compiler is the package `g++-14` (the one that CI installs there, and that the wiki's [Getting Started](https://github.com/petrinhu/GlintFx/wiki/Getting-Started) page lists), add `-DCMAKE_CXX_COMPILER=g++-14 -DCMAKE_C_COMPILER=gcc-14` to the `cmake -S . -B build` command. CMake does not look for the name `g++-14` on its own: without these two options, the configure step stops with "No CMAKE_CXX_COMPILER could be found".

To build the static library instead of the default shared one, add `-DBUILD_SHARED_LIBS=OFF` to the configure step.

**On Windows**, prepare the MSVC build environment before running the three commands above: the `Ninja` generator this project uses is a command-line generator and does not locate the MSVC compiler on its own (only the Visual Studio IDE generator does that, via the VS Setup API). Open a "Developer Command Prompt for VS 2022", or run `vcvarsall.bat x64` in a plain shell first - the same thing this project's own CI does, in the `windows` job's "Preparar ambiente do compilador (MSVC x64)" step in `.github/workflows/ci.yml` - and only then run the same `cmake -S . -B build -G Ninja ...` / `cmake --build build` / `ctest --test-dir build -LE host --output-on-failure` commands as above.

The Visual Studio project generator (`-G "Visual Studio 17 2022"`) is a separate path, and it does locate MSVC on its own without `vcvarsall.bat`. It works, with Visual Studio 2022 and the CMake floor this project declares (4.1 or newer) - but this project's own CI does not exercise it: the `windows` job in `.github/workflows/ci.yml` uses `Ninja` exclusively (see that file's `CI-WIN-GEN` comment for why). If you are building with Visual Studio 2026 instead, its generator (`Visual Studio 18 2026`) needs CMake 4.2 or newer to even be recognized, above this project's declared floor - that is a fact of CMake's own release notes, not something this project controls or has tested against.

Requirements: a C++23 compiler (GCC 14 or newer; GCC 13's partial C++23 support is not enough, measured against Ubuntu 24.04's default toolchain), **CMake 4.1 or newer** (glintfx's install-time pkg-config validator is built on CMake's own native pkg-config parser, `cmake_pkg_config()`, which needs that floor - see `PACKAGING.md`'s "CMake version requirement" section if your platform's package manager ships an older one; as of 27/08/2026 the `windows-latest` GitHub Actions runner does, measured, and so does Ubuntu 24.04's `apt` specifically if that is the exact release you target - `PACKAGING.md` explains why that no longer matches what this project's own CI tests), Ninja, and, on Linux, `libwayland-client`, `wayland-protocols` and EGL (`libwayland-egl` plus the vendor-neutral EGL dispatch library - `libglvnd` on Fedora/Arch/CachyOS, `libegl1`/`libegl-dev` on Debian/Ubuntu) development headers. On Linux you also need `pkg-config`. The tests, which are on by default, need Python 3 and, on Windows, PowerShell 7 (`pwsh`): without them, the configure step stops with an error.

The test suite's registered-case count is a property of the platform and of the machine that ran `cmake`, not a fixed number for the whole project, because several gates in `tests/CMakeLists.txt` only make sense - or have only been ported so far - on one platform and not the other, and one (`preci_selftest`) only registers when clang-format, clang-tidy and cppcheck were all found at configure time. This README deliberately states no total: the two times it did, the figure went stale within days, because, at the time, nobody working on this project had an MSVC toolchain at hand and the Windows figure was deduced rather than measured. Where the real figures live instead: `ctest --test-dir <build-dir> -N` on your own checkout, and the `parity` job of every CI run, whose summary prints the total each Linux and Windows leg actually registered (the raw `ctest -N` inventories are attached to the run as the `parity-inv-*` artifacts). A CI gate (`readme_volatile_numbers_test`, `tests/tools/check_readme_volatile_numbers.py`) reproves any digit written into the two platform paragraphs below, so a total cannot creep back in.

**On Linux**, the test suite registers more cases in shared mode than in static mode: the pair `visibility_test`/`visibility_selftest` only makes sense against a shared object and never registers in static mode.

**On Windows**, the test suite registers the same cases in shared and in static mode, because the Windows counterpart of that pair (`exports_win_test`/`exports_win_selftest`) is not gated off in static mode.

**How the two platforms relate, and who checks it.** This section states no total at all, and the gate `readme_volatile_numbers_test` (`tests/tools/check_readme_volatile_numbers.py`) reproves any digit written into the two paragraphs above, so no figure without a gate can appear here. Everything below is structure, and the structure is checked by the `parity` job. The two platforms do not register the same names, and they are not required to: what is required (the project's parity rule) is that no verification vanishes on one side. A case that exists under one name on Linux and under another on Windows, proving the same behaviour through that platform's own mechanism (the consumption, embedding, install-layout, output-name, port-privacy, exports and dependency-zero gates all take this shape, with a `_win` suffix on the Windows side), is declared as a pair in `tests/parity_aliases.txt`. A case that exists on one side only, because what it checks has no counterpart on the other (a Wayland protocol binding, a Windows runner probe), is declared as an accepted absence in `tests/parity_exceptions.txt`, each with its reason and the tracking item that will close it, or a marker saying the absence is permanent by design. The `parity` job in `.github/workflows/ci.yml` downloads the real `ctest -N` inventory that every Linux and Windows job produced, unions them per system, and reproves any name present on one side and missing on the other without a line in one of those two files, as well as any accepted absence whose tracking item is already marked done. The honest statement of parity is therefore not a number: it is that job being green on the run you are looking at, plus those two files, which you can read directly. Everything that merely scans the source tree (licence headers, third-party purity, zero dependency, header hygiene coverage, layer violations, the forbidden graphics term, the laws-table duplication, public name collision, blank install-dir rejection, the pkg-config validator, macro balance in public headers, the environment-fact sweep, and this README's own digit gate) runs on all five platforms. A gate that cannot exercise part of itself on one platform declares that part not applicable and prints how much it declared, rather than disappearing from the inventory or passing silently; `public_name_collision_test` and `dep_zero_selftest` are the two that do this on Windows today. Outside `ctest`, the `windows` job also runs PowerShell scripts under `tools/ci/` against the real compiled binary's own imports and exports; those checks are real and running, but they are not `ctest` cases and are not part of the totals above.

## Versioning and compatibility

glintfx tags releases as **`vMAJOR.MINOR.PATCH.TWEAK`**, four components, not three. This is a deliberate choice, not an oversight:

| Component | Bumps when |
|---|---|
| **MAJOR** | An API break: code that used to compile against glintfx no longer does. |
| **MINOR** | A new, backward-compatible feature. |
| **PATCH** | A bug fix, with no new feature and no break. |
| **TWEAK** | A build or packaging revision, with no code change at all. |

`SOVERSION` tracks `MAJOR`. **Before 1.0, `SOVERSION` is `0`**: the conventional Unix signal that the ABI can break at any time, and it is honest, because nothing here is stable yet. Once glintfx reaches 1.0, the table above applies in full, and a break in `MAJOR` becomes a promise glintfx keeps, not just a number.

glintfx tracks **three separate compatibility contracts**, not two, because a binary is not the only thing a consumer can lose:

- **API**: does code that compiled before still compile.
- **ABI**: does a binary linked before still link and run.
- **File format**: does a file glintfx wrote before still load. This is the one a rebuild cannot fix: a `.so` break sends the consumer back to their compiler, but a broken save file is gone. Any file format glintfx ships follows the same MAJOR/MINOR discipline as API and ABI, and a new MAJOR reader keeps reading every format version it ever wrote.

### Pinning a version in your own project

"Pinning" means telling your build to always use one exact, specific copy of glintfx, instead of whatever the latest commit happens to be at the moment you build. **If you do not pin, a later build of your own project can silently pull in a glintfx that compiles differently, links differently, or behaves differently than the one you tested against** - before 1.0 (see the table above), that is not a rare edge case, it is the expected state of this repository at any given moment.

**The most recent tag at the time of writing is `v0.19.1.0`** (see "Status" above). Pin to it, or to any earlier tag (`git tag --list 'v*' --sort=-v:refname` against a clone lists them all, newest first) - `GIT_TAG` takes a tag name exactly the way it takes a commit SHA:

```cmake
include(FetchContent)
FetchContent_Declare(
  glintfx
  GIT_REPOSITORY https://github.com/petrinhu/GlintFx.git
  GIT_TAG        v0.19.1.0
)
FetchContent_MakeAvailable(glintfx)
```

A raw commit SHA still works in the same `GIT_TAG` field (find one with `git ls-remote https://github.com/petrinhu/GlintFx.git main`), and is the only option if you need a point between two tags, but a tag name is easier for a teammate to recognize later. **This is not a stability promise:** every tag published so far is still pre-1.0, `SOVERSION` is still `0`, and the table above governs what a future version bump does and does not break - none of it applies yet, because `MAJOR` itself has not moved past `0`. See ["Embedding via `add_subdirectory`/`FetchContent`"](PACKAGING.md#embedding-via-add_subdirectoryfetchcontent) in `PACKAGING.md` for the full embedding reference, and the wiki's [Pinning a Version](https://github.com/petrinhu/GlintFx/wiki/Pinning-a-Version) page for a walkthrough written for someone doing this for the first time.

## API reference

The public error-handling contract (the type every fallible function returns, why reading it wrong is a precondition violation rather than a recoverable error, and how the public surface is checked against name collisions on five platforms) is documented in [`docs/api-conventions.md`](docs/api-conventions.md). It is the template every later API review is checked against, not prose to be taken on faith: every rule cites the test that proves it.

What every public function and type does, area by area, each page with a working example and written for someone new to C++ builds, is on the [wiki](https://github.com/petrinhu/GlintFx/wiki): [Core](https://github.com/petrinhu/GlintFx/wiki/API-Core) (errors, version, 2D math, color, time), [Window and Display](https://github.com/petrinhu/GlintFx/wiki/API-Window-and-Display), [Graphics Context](https://github.com/petrinhu/GlintFx/wiki/API-Graphics-Context), [Main Loop](https://github.com/petrinhu/GlintFx/wiki/API-Main-Loop), [Draw 2D](https://github.com/petrinhu/GlintFx/wiki/API-Draw-2D), [PNG images](https://github.com/petrinhu/GlintFx/wiki/API-PNG) and [Node View](https://github.com/petrinhu/GlintFx/wiki/API-Node-View). The wiki is a copy of [`docs/wiki/`](docs/wiki/) in this repository; the copy is made by hand for now, and automatic publishing is planned. The wiki describes only released code.

## Changes

See [`CHANGELOG.md`](CHANGELOG.md): one dated section per version tag (`vA.B.C.D`), newest first; the sections for `0.4.1.0` through `0.5.2.0` were written after those releases shipped. The compare links at the bottom of the file go up to the most recent tag.

## License

glintfx is licensed under the **GNU Affero General Public License v3.0 or later** (AGPL-3.0-or-later), with an **additional permission for Valve's Steamworks SDK**, given under section 7 of that license. The full texts are in [`LICENSE`](LICENSE) (the AGPL, unchanged) and [`STEAMWORKS-EXCEPTION.md`](STEAMWORKS-EXCEPTION.md) (the additional permission).

Copyright (C) 2026 Petrus Alves da Silva Costa.

The list below is a short summary in plain language. **It is not legal advice.** If it and the two files seem to say different things, the two files apply.

- **What you may do.** You may use, study, change and share glintfx, also in commercial work, and sell what you make with it. If you use your program only yourself, and give no copy of it to anyone, the AGPL asks nothing of you.
- **What you must do when you distribute.** When you give or sell a copy of a program built on glintfx to anyone, the whole program, your own code included, must be under the AGPL. The people who receive it must also get its complete source code, or a way to get it, as the AGPL describes. Give them a copy of `LICENSE` too, and keep `STEAMWORKS-EXCEPTION.md` next to it.
- **Use over a network.** Letting people use a program over a network is not the same as giving them a copy, but it can bring a similar duty: if they use a program built on glintfx that way, section 13 of the AGPL can require you to offer them its complete source code.
- **A closed-source game is not possible.** If you distribute a game made with glintfx, you cannot keep its source code to yourself. The Steamworks permission does not change this.
- **What the additional permission adds.** You may combine glintfx with the Steamworks SDK and with the Steam libraries that run inside your program, and distribute the result. The source code that you give does not need to include Valve's files as Valve publishes them. It must still include the rest of the program, and every change that you make to Valve's files.
- **What the permission does not do.** It covers only the Steamworks SDK and those Steam libraries: with any other library, the AGPL applies as usual. It gives you no right in Valve's software. You get the SDK from Valve and follow Valve's terms yourself, and the glintfx project makes no statement about what those terms allow, or about whether any store will accept your program.
- **If you change glintfx**, you may keep the permission in your version or remove it, as section 7 of the AGPL allows. The AGPL no longer allows a copy without it to be distributed combined with those Steam libraries.
- **Your own code.** You may give the same permission for the code that you write (point 7 of `STEAMWORKS-EXCEPTION.md`). If you do not, the people who receive your program may not be able to pass it on combined with Steamworks.
- **Not covered here:** the art, sound, maps and other data of your game, and the terms of any store. For those, and for your own case, ask a lawyer.

## Third-party files

Almost everything in this repository is written from scratch under AGPL-3.0-or-later, with the additional permission described in "License" above. One file is the narrow, explicitly recorded exception: [`third_party/khronos/gl.xml`](third_party/khronos/gl.xml), the Khronos Group's own machine-readable OpenGL API registry, vendored verbatim under its own Apache-2.0 license so this project's build-time code generator (`tools/gl_registry_codegen/`) can resolve the OpenGL 3.3 core function list on every one of this project's five target platforms. See [`third_party/khronos/README.md`](third_party/khronos/README.md) for the full provenance record (source URL, upstream commit, retrieval date, `sha256`) and why this one file needed an exception. `gl.xml` keeps its Apache-2.0 license, and the Steamworks permission does not apply to it. Everything this generator produces at build time is glintfx's own code, under the same terms as the rest of the project. No file of Valve's Steamworks SDK is in this repository: to build a program that uses the SDK, get it from Valve.

## More documentation

- [`docs/api-conventions.md`](docs/api-conventions.md): the public error-handling contract, in depth.
- [`docs/node-view-and-matching.md`](docs/node-view-and-matching.md): the eight-fact contract a consumer implements so the style engine can see their own UI tree, and how a style rule is judged against one node today.
- [`docs/wayland-display.md`](docs/wayland-display.md): internal engineering notes on how glintfx talks to a Wayland compositor - not a public API yet, useful background for anyone reading the platform layer.
- [`docs/window-portability-matrix.md`](docs/window-portability-matrix.md): the window handle's own Linux-vs-Windows behavior, effect by effect, with what is proven identical, what is a declared divergence, and what is still being measured, each backed by the test that produced it.
- [`docs/gl-loop-portability-matrix.md`](docs/gl-loop-portability-matrix.md): the same treatment for the GL context handle and the main loop - what is proven identical on both systems, what is only measured, and what nothing exercises yet.
- [`docs/draw2d-portability-matrix.md`](docs/draw2d-portability-matrix.md): the same treatment for the 2D renderer.
- [`PACKAGING.md`](PACKAGING.md): reference for packagers and consumers: install layouts, embedding, static linking.
- [`CHANGELOG.md`](CHANGELOG.md): what changed, release by release.

The project's internal engineering documents (governance rules, the C++ style contract, the testing manual, audit reports, and the task table) are written in Portuguese, the maintainer's working language, and are not required reading to use glintfx. The governance rules (`GODS_LAWS.md`) and the task table (`TODO.md`) are at the repository root, and the manuals (`CONTRACT.md`, `TESTES.md`, `AUDITORIAS.md`) are in [`docs/manuals/`](docs/manuals/), for anyone curious how the project is run.

## Acknowledgments

glintfx is written by one maintainer, but not in a vacuum. The people below shaped the maintainer's work in general, not necessarily glintfx on its own; where a contribution reached glintfx directly, it is named as such below.

- **El [Iagows](https://github.com/iagows)** (the maintainer's brother), a computer engineer whose training shaped how the maintainer thinks about technology, and who has given advice on architecture and stack choices across the maintainer's projects.
- **Od Fuinha Minduim, Thiago MadDog and Thiago Arcanjo**, IT professionals who have given tips on testing, architecture, QA, security and CI over the years.
- **The #metaleiros-PE crew**, a longstanding friendship and a source of ongoing feedback.

### Special thanks: Gus Dragon, Revisor Adversarial de Design

Gus Dragon, the maintainer's son, holds the title his father gave him: **Revisor Adversarial de Design** (roughly, "adversarial design reviewer": someone who questions a system's structure and looks for how it will break, before it exists, not just someone who plays the finished thing). On 21/08/2026 he asked, naming glintfx by name: "GlintFx e Mapeditor façam blocos especiais pra isso" (make glintfx and the map editor build special blocks for that). That request became glintfx's generic tile-marking mechanism: each map cell carries an opaque, author-defined mark, checked against a per-query traversal mask, with no game-specific meaning ever known to glintfx itself. It is the one entry on this list with a direct, verifiable line into glintfx's own code, not a general influence on the maintainer's work.
