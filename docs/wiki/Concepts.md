# Concepts

The words and ideas below come up throughout glintfx's documentation. Each
one is explained once, here, so no other page has to stop and re-explain
it.

## Framework, library and application

An **application** (or "app") is a finished program you run directly: a
game, a text editor, a web browser.

A **library** is a collection of ready-made building blocks. A program's
own code calls them when it wants to, and the program stays in charge: it
runs its own main loop and decides what happens next.

A **framework** also brings ready-made building blocks, but it turns the
control around. The framework runs the main loop and calls the program's
own code at points that the framework defines. This is called *inversion
of control*.

glintfx is a framework, not a library and not an application. On its own
it does not show anything. A program opens a few pieces through glintfx
(see "The shape of a glintfx program" below), and then hands control to
glintfx's main loop, which calls the program's code once per frame. A
program that already has a main loop of its own can drive glintfx frame by
frame instead: this is an advanced use, described in
[API Reference: Main Loop](API-Main-Loop). glintfx is not a finished game
either: it brings no game rules and no content. The test programs and the
examples in the repository exist to prove and to show how glintfx works;
they are not "the product".

## The shape of a glintfx program

Today, a program opens these pieces itself, through glintfx, and then
hands control to the main loop. Each piece after the first needs one or
more of the pieces before it, so they open in this order. Knowing that
order makes the API reference pages easier to follow, since each one
assumes you already have what the previous one opens:

1. **Display** - the one connection to the display server (Wayland on
   Linux, the equivalent on Windows). Everything else needs one of these
   open first.
2. **Window** - a real, visible window, opened against that display.
3. **Graphics context** - the connection to the graphics card (through
   OpenGL), opened on top of that window, which is what actually lets a
   program draw.
4. **Main loop** - opened over all three above. When your program calls
   `run()`, the loop takes control: it keeps calling your own code, once
   per frame, for as long as the program runs, pumping the system's
   events, telling you whether this frame should draw, and presenting what
   you drew.
5. **2D renderer** - opened over a graphics context. It draws filled
   rectangles and quadrilaterals (shapes with four corners) inside the
   frames the main loop asks you to draw.

Each of those pieces is documented on its own wiki page, in this same
order: [Window and Display](API-Window-and-Display), [Graphics Context](API-Graphics-Context),
[Main Loop](API-Main-Loop), [Draw 2D](API-Draw-2D). The keyboard and the
mouse belong to the window, and have a page of their own:
[Input](API-Input). What still has no
public API, and so no page here, is the rest of what a finished program
would need: gamepad input, typed text, drawing text, sound, and
decoding font and sound files. Reading image files has begun: glintfx
decodes PNG files into pixels a texture can be made from (see
[PNG images](API-PNG)), though not an interlaced PNG yet, and no other
image format. Decoding needs no display, window or graphics context; only
making the texture needs a 2D renderer. Drawing images has public names too,
in the texture API, which is in every version tag from `v0.7.0.0` on. That
API is not yet called stable, and its names may still change: see the
[Textures](API-Draw-2D#textures) section of Draw 2D, and
[Texture atlas](API-Texture-Atlas), which puts many small pictures into
one texture. See the main README's
["Status"](https://github.com/petrinhu/GlintFx#status-pre-10-under-active-construction)
section for the current, dated list of what exists versus what is only
planned.

## Compiling, linking, and "building"

Computers do not run the C++ source code (`.cpp`/`.hpp` files) you or a
library's author writes directly. Two steps turn it into something they
can run:

1. **Compiling**: a program called a compiler translates source code into
   machine instructions, one source file at a time.
2. **Linking**: another program (often part of the same toolchain)
   combines all of those translated pieces - your own program's, plus
   the compiled code of glintfx and of every library it uses - into one
   final, runnable
   program.

"Building" a project means running both steps, usually many times over
(once per source file), in the right order. A **build system** (glintfx
uses CMake and Ninja) is the tool that works out that order and runs the
compiler and linker for you, so nobody has to type each of those commands
by hand.

## Header vs. source file

glintfx's code is made of two kinds of files:

- **Header files** (ending in `.hpp`), which describe *what* a piece of
  glintfx offers - the names of its functions and types - without
  necessarily containing the actual logic. A program that wants to use
  glintfx includes (`#include`s) the headers it needs.
- **Source files** (ending in `.cpp`), which contain the actual logic
  that makes those functions work. These get compiled once, when
  glintfx itself is built, and a consumer never needs to look inside them.

glintfx's public headers, the ones a consumer is meant to `#include`, live
under `include/glintfx/` in the source tree; everything under `src/` is
glintfx's own internal implementation.

## API and ABI

| Term | What it promises | Example of breaking it |
|---|---|---|
| **API** ("Application Programming Interface") | The functions, types and rules a library or a framework promises to a programmer writing *source code* against it. | glintfx renames a function. Your `.cpp` file no longer compiles - you find out immediately, at build time. |
| **ABI** ("Application Binary Interface") | Whether an *already-compiled* program keeps working against a newer, already-compiled copy of the library, with no recompile. | glintfx reorders the fields inside a public struct. Your program still compiles, but crashes or reads garbage at runtime - a much harder bug to trace back to the dependency. |

A change can break one without breaking the other, which is why glintfx
tracks them as two separate promises (see the main README's
["Versioning and compatibility"](https://github.com/petrinhu/GlintFx#versioning-and-compatibility)
section for exactly how a version number reflects each).

## Dependency, and "zero dependencies"

A **dependency** is another piece of software a project needs in order to
build or run - a library it calls into, a tool it needs at build time.
glintfx deliberately has **zero dependencies** beyond the C++ standard
library (the parts of C++ that ship with every compiler) and the operating
system's own interfaces (Wayland on Linux, Win32 on Windows, and so on).
This is a real, load-bearing design decision, not an accident: it means
image decoding (the PNG reader, today), font rendering, audio mixing and
similar work are all written from scratch inside glintfx itself, or will
be when they arrive, rather than pulled in from elsewhere.

## Pre-1.0, and what "0.x" means

Version numbers with a leading `0` (like `0.3.1.0`) are a long-standing
convention across software: they mean "this is not finished, and the way
you call it can still change without warning between releases." Once a
project reaches version `1.0`, that changes - see the main README's
["Versioning and compatibility"](https://github.com/petrinhu/GlintFx#versioning-and-compatibility)
section for exactly what glintfx promises before and after that point.
glintfx is `0.x` today: parts of it that exist can still change shape, and
large parts of what it aims to do do not exist yet at all. The README's
own ["Status"](https://github.com/petrinhu/GlintFx#status-pre-10-under-active-construction)
section is the up-to-date, dated statement of exactly what is real right
now.

## AGPL-3.0-or-later, in plain language

glintfx is licensed under the **GNU Affero General Public License v3.0 or
later**, with one additional permission for Valve's Steamworks SDK. A
software license is the legal document that says what you are allowed to
do with a piece of software, and what you must do in exchange.

In plain language:

- You **may** use, study, and change glintfx freely.
- If you **distribute** a program built on it, or run it as a **service
  other people connect to over a network**, you must also offer the
  *complete source code* of your own program, under the same license, to
  whoever receives it.
- The **additional permission** lets such a program also use the
  Steamworks SDK. The source code you offer does not need to include
  Valve's own files, but it still includes all of your own code. The
  permission gives you no right in Valve's software: you get the SDK
  from Valve and follow Valve's terms yourself.

**Example.** A studio builds a closed-source game engine using glintfx
internally, never handing anyone a copy: the AGPL does not require
anything from them yet. The moment they sell that game to a single
player, or let anyone connect to a server running it, the obligation
above kicks in.

This is a **copyleft** license: it exists specifically to stop someone
from taking a free, open project like glintfx and building a closed,
proprietary product on top of it without giving anything back, and the
Steamworks permission does not change that. If you are considering
glintfx for something that will not itself be open source, read the
[full license text](https://github.com/petrinhu/GlintFx/blob/main/LICENSE),
the [additional permission](https://github.com/petrinhu/GlintFx/blob/main/STEAMWORKS-EXCEPTION.md)
and the README's ["License"](https://github.com/petrinhu/GlintFx#license)
section carefully, ideally with someone who can advise you on what they
require in your specific case. This wiki page is an introduction, not
legal advice.

## Where the deeper documentation lives

This wiki stays intentionally small and introductory. Once these concepts
make sense, the source of truth for everything else lives in the
repository itself, and this wiki links to it rather than repeating it:

- [`README.md`](https://github.com/petrinhu/GlintFx#readme) - what exists
  today, supported platforms, how to consume glintfx, licensing.
- [`docs/api-conventions.md`](https://github.com/petrinhu/GlintFx/blob/main/docs/api-conventions.md) -
  the error-handling contract every glintfx function follows.
- [`PACKAGING.md`](https://github.com/petrinhu/GlintFx/blob/main/PACKAGING.md) -
  for anyone packaging glintfx for a Linux distribution, or embedding it
  by source in their own build.
- [`CHANGELOG.md`](https://github.com/petrinhu/GlintFx/blob/main/CHANGELOG.md) -
  what changed in each version tag.
