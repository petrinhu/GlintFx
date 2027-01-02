# glintfx wiki

Welcome. This wiki is written for someone who is new to computing in general,
not only new to glintfx: every technical word is explained the first time it
is used, and nothing here assumes you have built C++ software before.

## What glintfx is, in plain language

glintfx is a **framework**: a piece of software that does not run by
itself, but that runs the main loop of the program built on it and calls
that program's own code at fixed moments, such as "update the game now"
and "draw the frame now". Think of a theater: the theater runs the show
and calls each actor on stage at the right moment, so each actor only has
to know their own part. A **library** works the other way around. It is
like a box of tools: the program picks up a tool when it needs one, and
stays in charge of everything else.
[Concepts](Concepts#framework-library-and-application) explains the
difference.

Concretely, glintfx aims to give a 2D game or app all of the following, so
that whoever builds on top of it only has to write their own game or app
logic: a window on the screen, a way to keep drawing new frames over time
(the "main loop"), 2D drawing, keyboard/mouse/gamepad input, sound, text,
loading files, and 2D math (positions, sizes, rotations).

**Not all of that exists yet.** glintfx is version **0.x** (see
[Concepts](Concepts) for what that number means), still being built one
piece at a time. The [main README](https://github.com/petrinhu/GlintFx#status-pre-10-under-active-construction)
states, with a date attached, exactly what is real today versus what is
only planned - read that section before assuming a feature exists.

## Where to go from here

- **[Getting Started](Getting-Started)** - how to get a copy of the source
  code onto your own computer, turn it into a working program (this is
  called "building" or "compiling"), and see it work for the first time.
- **[Concepts](Concepts)** - the handful of ideas and words (framework,
  library and application, what a "build system" does, what the AGPL license asks of
  you) that make the rest of this project's documentation make sense.
- **[Pinning a Version](Pinning-a-Version)** - how to lock your own
  project to one exact, unchanging copy of glintfx, and what breaks if
  you skip this step. Read this before glintfx becomes a real dependency
  of anything you ship.
- **[README](https://github.com/petrinhu/GlintFx#readme)** - the
  authoritative, always-current statement of what glintfx is, what state
  it is in, which operating systems it targets, and how to consume it from
  your own project once you are past your first build.
- **[docs/api-conventions.md](https://github.com/petrinhu/GlintFx/blob/main/docs/api-conventions.md)** -
  once you are ready to actually call glintfx's functions from your own
  code, this explains the one pattern every function that can fail uses to
  report that failure.

### API reference

What every function and type does today, area by area, each with a
working example. Only the areas that are complete and stable are listed
here - see the main README's ["Status"](https://github.com/petrinhu/GlintFx#status-pre-10-under-active-construction)
section for what is still being built.

- **[API Reference: Core](API-Core)** - error handling, versioning, 2D
  math, color and time. Start here: almost everything else builds on the
  error-handling pattern this page explains first.
- **[API Reference: Window and Display](API-Window-and-Display)** -
  connecting to the display and opening a real window, tested on both
  Linux and Windows.
- **[API Reference: Graphics Context](API-Graphics-Context)** - opening
  an OpenGL 3.3 core context on top of a window, also tested on both
  Linux and Windows, and actually drawing something.
- **[API Reference: Main Loop](API-Main-Loop)** - the piece that keeps
  calling your own code once per frame and presents at whatever cadence
  the display can sustain. Proven live on both Linux and Windows as of
  2026-09-15, before the `v0.6.1.0` fix, including a real
  minimized-then-restored window on Windows - the page
  says exactly which few effects still have no live proof on either
  system.
- **[API Reference: Input](API-Input)** - the keyboard and the mouse of a
  window: whether a key is down, how many times it was pressed, where the
  mouse is, and every event in order. Gamepads and typed text are not here
  yet.
- **[API Reference: Draw 2D](API-Draw-2D)** - filled rectangles and
  quadrilaterals (four-cornered shapes) drawn into a graphics context, in
  layers, in as few draw calls (one instruction sent to the graphics card
  each) as the order allows, with one report per frame. Its
  [Textures](API-Draw-2D#textures) section is part of the texture API, which
  is not yet called stable: see [In progress](#in-progress), below.
- **[API Reference: Draw 2D shapes](API-Draw-2D-Shapes)** - the filled and
  outlined shapes (triangles, lines, rectangles, ellipses), the line caps,
  the outline alignments, and how smooth curves are drawn.
- **[API Reference: PNG images](API-PNG)** - decoding a PNG file into
  pixels, making a texture from them, and reading what the file says about
  its size, color and text. Interlaced PNG files are not decoded yet. The
  texture is made by the texture API, which is not yet called stable.
- **[API Reference: Node View](API-Node-View)** - the one contract from
  the future style engine that is already public and stable: the table
  of callbacks your own UI tree implements so glintfx can inspect it.

### In progress

Areas that are not yet called stable: their public names may still change
before they are.

- **[API Reference: Texture atlas](API-Texture-Atlas)** - packing many small
  pictures into one texture, and where each one sits in it. It belongs to the
  texture API, as the [Textures](API-Draw-2D#textures) section of Draw 2D
  does. Every version tag from `v0.7.0.0` on has that API, and it is not
  yet called stable (as of 2026-12-22).
- **[Organizing game objects](Organizing-Game-Objects)** - how to keep a
  game's objects in plain structs and containers, update them in an order
  you write once, and point at one that can go away. A draft written before
  the code. Every version tag from `v0.15.0.0` on has the app module it
  builds on, and it is not yet called stable (as of 2027-01-02).

### Experimental parts

Four parts of glintfx are installed with its headers but marked **experimental**: reading a whole file into memory (`glintfx/platform/asset/file.hpp`), reading a PNG file from disk and decoding it in one call (`glintfx/platform/asset/png_file.hpp`), reading the whole standard input in binary (`glintfx/platform/io/stdin_bytes.hpp`, from `v0.19.0.0` on), and the pieces of the future style-sheet engine (`glintfx/gfss/`). "Experimental" means you can try them, but they may change or disappear in any later version, even one whose number suggests only a small change. Do not build something you ship on them yet. They get no page of their own here until that label is removed (the [PNG images](API-PNG) page mentions the PNG file reader, with its label); the main README's ["Status"](https://github.com/petrinhu/GlintFx#status-pre-10-under-active-construction) section says what each one does.

## A word about the license, before you invest time

glintfx is licensed under the **GNU Affero General Public License v3.0 or
later (AGPL-3.0-or-later)**, with one additional permission for Valve's
Steamworks SDK. In short, and in plain language: you can use, study, and
modify glintfx freely, but if you distribute a program built with it
(including running it as a network service others connect to), you must
also make the complete source code of your own program available under the
same license. The additional permission lets that program also use the
Steamworks SDK, without Valve's own files in the source code you share. It
does not let you keep your own code closed, and it gives you no right in
Valve's software: you get the SDK from Valve and follow Valve's terms
yourself. This is a real, meaningful obligation for commercial or
closed-source use, not a formality: read the
[full license text](https://github.com/petrinhu/GlintFx/blob/main/LICENSE),
the [additional permission](https://github.com/petrinhu/GlintFx/blob/main/STEAMWORKS-EXCEPTION.md)
and the README's own ["License"](https://github.com/petrinhu/GlintFx#license)
section before deciding to build on glintfx, especially if what you are
building will not itself be open source.
