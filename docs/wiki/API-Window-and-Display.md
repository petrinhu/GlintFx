# API reference: Window and Display

This is the area a consumer touches first: connecting to the display
server and opening a real, visible window, tested and proven to behave
the same way on Linux and Windows today (see [`docs/window-portability-matrix.md`](https://github.com/petrinhu/GlintFx/blob/main/docs/window-portability-matrix.md)
for the exact, row-by-row proof). A window on its own has nothing drawn
inside it - see [API Reference: Graphics Context](API-Graphics-Context),
[API Reference: Main Loop](API-Main-Loop) and [API Reference: Draw 2D](API-Draw-2D)
for the pieces that build on top of a window to actually draw, and
[API Reference: Input](API-Input) for its keyboard and its mouse.

Before reading this page, read [API Reference: Core](API-Core)'s "Error
handling" section - every fallible function below returns a
`gltfx_rslt<T>`, and this page assumes you already know how to read one.

## Display

[`display.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/platform/window/display.hpp) -
your program's one connection to the display server (Wayland on Linux,
the equivalent on Windows). You need exactly one of these before you can
open a window.

| Name | Effect |
|---|---|
| `gltfx_display::open()` | Connects to the display server. Returns a working `gltfx_display` on success, or a `gltfx_err` on failure - never a half-open connection. |
| `display.is_open()` | Whether the connection is currently open. |
| `display.pump_events()` | Lets the display server tell your program about anything that happened (a window being resized, a key being pressed, the user requesting to close the window, and so on). Call this once per frame. It does not wait for events to arrive: it handles what is already waiting and returns. Each call that succeeds also renews `window.input()` of every window that has no open loop. The one exception is Windows: while the user moves or resizes a window, or has the menu of one open, the system keeps the call until that action ends. During a long load, go on calling it: [API Reference: Input](API-Input)'s "While you load" section says why, and what to do when the call fails. |
| *(destructor)* | Closing happens automatically when a `gltfx_display` goes out of scope - there is no separate `close()` to remember to call. |

**A `gltfx_display` must outlive every `gltfx_window` opened from it** -
destroying the display first is undefined behavior.

## Window

[`window.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/platform/window/window.hpp) -
a real, visible window, opened against an already-open display.

| Name | Effect |
|---|---|
| `gltfx_window::open(display, desc)` | Opens a window described by a `gltfx_window_desc` (below), against `display`. Returns the open window or a `gltfx_err`. |
| `window.is_open()` | Whether the window is currently open. |
| `window.logical_size()` | The window's size in the window system's own units - a `gltfx_window_size{width, height}`. |
| `window.pixel_size()` | The window's size in actual framebuffer pixels - the number your renderer needs. **This differs from `logical_size()` on a HiDPI display** - always read this one when deciding how many pixels to draw into, never the logical size. |
| `window.state(bit)` | Whether one of `gltfx_window_state_bit::{active, maximized, fullscreen, suspended}` is currently true. On Windows, `fullscreen` always reads `false` today. |
| `window.close_requested()` | `true` once the user has asked to close the window (clicked the close button, for instance). This never resets back to `false` - check it once per frame and end your loop when it turns true. |
| `window.set_title(title)` | Changes the window's title after it is already open. An empty title is valid, and clears it. |
| `window.input()` | The keyboard and the mouse of this window, as a `const gltfx_input &`. [API Reference: Input](API-Input) explains it; include [`input.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/platform/input/input.hpp) to use it. The reference stays good when you move the `gltfx_window`. It ends when the window is destroyed, or when you assign another window to the same variable. Do not call it on a window you moved from. |

`gltfx_window_desc` - what you fill in before calling `open()`:

| Field | Effect |
|---|---|
| `title` | The window's initial title text. |
| `application_id` | An identifier for your application (used by the desktop environment - a taskbar icon lookup key, for instance). |
| `logical_size` | The window's starting size, as a `gltfx_window_size{width, height}`. **Both dimensions must be non-zero** - `open()` refuses a zero width or height before either platform's own window system ever sees the request. |

## Minimal working example

The shortest path from nothing to a real, visible window that stays open
until the user closes it - the same walkthrough as the wiki's [Getting
Started](Getting-Started) page, repeated here because a reference page
should not send you away empty-handed. If you change one, change the
other.

```cpp
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

int main() {
    auto display_result = glintfx::gltfx_display::open();
    if (!display_result.has_value()) {
        return 1;
    }
    glintfx::gltfx_display display = std::move(display_result.value());

    glintfx::gltfx_window_desc desc{};
    desc.title = "Hello, glintfx";
    desc.application_id = "com.example.hello";
    desc.logical_size = {800, 600};

    auto window_result = glintfx::gltfx_window::open(display, desc);
    if (!window_result.has_value()) {
        return 1;
    }
    glintfx::gltfx_window window = std::move(window_result.value());

    while (!window.close_requested()) {
        if (!display.pump_events().has_value()) {
            break;
        }
    }

    return 0;
}
```

## What is not here yet

Nothing in this window is drawn on by the code on this page alone - that
needs a graphics context and, to keep drawing every frame, a main loop
(both exist and are documented, see "See also" below). There is still no
gamepad input anywhere in glintfx, and no typed text: the keyboard arrives
as keys, never as characters.

## See also

- [API Reference: Core](API-Core) - the error-handling pattern and the
  math types used throughout this page.
- [API Reference: Graphics Context](API-Graphics-Context) - the next
  piece, opened on top of the window this page documents.
- [API Reference: Main Loop](API-Main-Loop) - draws every frame, driven
  by a display, window and graphics context together.
- [API Reference: Draw 2D](API-Draw-2D) - draws filled rectangles and
  quadrilaterals inside that window.
- [API Reference: Input](API-Input) - the keyboard and the mouse of that
  window.
- [Getting Started](Getting-Started) - the full build-from-source
  walkthrough this example is drawn from, continued through opening a
  graphics context and running the loop.
