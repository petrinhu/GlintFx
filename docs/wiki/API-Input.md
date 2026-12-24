# API reference: Input

The keyboard and the mouse of a window: which keys and buttons are down,
how many times each one was pressed, where the mouse is, how far the wheel
turned, and the list of everything that happened, in order. Same public API
on Linux and Windows.

**Not here yet:** gamepads, typed text (a name, a chat line), and which letter
is printed on a key. On this page a key is a *place* on the keyboard. Read
["What this page does not cover"](#what-this-page-does-not-cover-stated-so-it-is-not-assumed)
before you plan around any of these.

Before reading this page, read [API Reference: Core](API-Core)'s "Error
handling" section, [API Reference: Window and Display](API-Window-and-Display)
and [API Reference: Main Loop](API-Main-Loop): the input belongs to a window,
and it changes once per turn of the loop.

## What do you want to do?

Every answer comes from `window.input()`, called `input` on this page. `key`
is a name such as `glintfx::gltfx_physical_key::space_key`, and `button` is a
name such as `glintfx::gltfx_mouse_button::left`.

| You want to | Read |
|---|---|
| [Know whether a key is down](#is-a-key-down) | `input.key_is_down(key)` |
| [Jump, or choose in a menu, once per press](#react-to-one-press) | `input.key_presses_this_step(key) > 0` |
| [Point or aim with the mouse](#read-the-mouse) | `input.mouse_pixel_position()` |
| [Do something while a mouse button is held](#read-the-mouse) | `input.mouse_button_is_down(button)` |
| [Know where a click landed](#read-the-mouse) | the event `mouse_button_pressed` in `input.events()` |
| [Zoom or scroll with the wheel](#read-the-mouse) | `input.wheel_notches_this_step().y` |
| [Move a character](#move-a-character) | `input.key_is_down(key)`, and the time that passed |
| [Drag and drop](#drag-and-drop) | `input.events()`, in order |
| [Answer a shortcut such as Ctrl+Tab](#answer-a-shortcut) | the event `key_pressed`, with `gltfx_held_modifiers_of(event)` |
| [Let the player choose the keys](#let-the-player-choose-the-keys) | `physical_key` of the event `key_pressed` |
| [Pause when the user goes to another window](#when-the-user-goes-to-another-window) | `window.state(glintfx::gltfx_window_state_bit::active)` |

These are three ways to read the same facts:

- **State:** what is true at the end of the step, such as `key_is_down()` and
  the position of the mouse.
- **Counts:** how many times something happened in the step, such as
  `key_presses_this_step()`.
- **Events:** in which order it happened, and where the mouse was each time.

A **step** is one turn of the loop: one call of `step()`, which `run()` makes
for you on every tick. The answers change when a step closes, and stay the same
until the next one does (see
["When the answers change"](#when-the-answers-change)).

## Is a key down?

```cpp
#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/window/window.hpp>

bool wants_to_go_right(const glintfx::gltfx_window &window) {
    const glintfx::gltfx_input &input = window.input();
    return input.key_is_down(glintfx::gltfx_physical_key::letter_d) ||
           input.key_is_down(glintfx::gltfx_physical_key::arrow_right);
}
```

`window.hpp` only says that `gltfx_input` exists. Include `input.hpp` to use
it.

A key has the name of what a United States keyboard prints there. On a French
keyboard, the places of `letter_w`, `letter_a`, `letter_s` and `letter_d`
print Z, Q, S and D, and they are still the same four keys under the same
fingers. For movement, that is what you want.

`key_is_down()` answers for the end of the step. In a slow frame, a key can
go down and up again inside one step, and then it is not down at the end. To
count that short tap too, ask for both:
`input.key_is_down(key) || input.key_presses_this_step(key) > 0`.

## React to one press

```cpp
#include <glintfx/platform/input/input.hpp>

void jump(); // yours

void react(const glintfx::gltfx_input &input) {
    if (input.key_presses_this_step(glintfx::gltfx_physical_key::space_key) > 0) {
        jump();
    }
}
```

Holding the key does not count again. While a key is held, repeats arrive as
events of their own, `key_repeated`, and the count of presses leaves them out.

**If your physics runs in fixed steps**, read the count once per frame and
keep the answer until a fixed step uses it. Read inside the fixed step, a
press is lost in a frame that runs none, and counts twice in a frame that
runs two.

```cpp
#include <cstdint>

#include <glintfx/core/fixed_step.hpp>
#include <glintfx/core/time.hpp>
#include <glintfx/platform/input/input.hpp>

void jump();     // yours
void simulate(); // yours: one fixed step of your physics

struct game {
    glintfx::gltfx_fixed_step physics{.dt = {.nanoseconds = 10'000'000}, .max_steps = 8};
    bool jump_asked = false;

    // Call it from on_frame, with the tick's own elapsed.
    void advance(const glintfx::gltfx_input &input, glintfx::gltfx_duration elapsed) {
        if (input.key_presses_this_step(glintfx::gltfx_physical_key::space_key) > 0) {
            jump_asked = true;
        }
        const glintfx::gltfx_fixed_step_result fixed =
            glintfx::gltfx_fixed_step_accumulate(physics, elapsed);
        for (std::uint32_t i = 0; i < fixed.steps; ++i) {
            if (jump_asked) {
                jump();
                jump_asked = false;
            }
            simulate();
        }
    }
};
```

## Read the mouse

```cpp
#include <glintfx/core/vec2.hpp>
#include <glintfx/platform/input/input.hpp>

// Yours:
void aim_at(glintfx::gltfx_vec2_screen pixel);
void shoot_at(glintfx::gltfx_vec2_screen pixel);
void zoom(float notches);

void read_the_mouse(const glintfx::gltfx_input &input) {
    if (input.mouse_is_inside_window()) {
        aim_at(input.mouse_pixel_position());
    }
    zoom(input.wheel_notches_this_step().y);

    for (const glintfx::gltfx_input_event &event : input.events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::mouse_button_pressed &&
            event.mouse_button == glintfx::gltfx_mouse_button::left) {
            shoot_at(event.mouse_pixel_position);
        }
    }
}
```

- **Position.** (0, 0) is the upper left corner of the window's area, and y
  grows down. `mouse_pixel_position()` is in the unit of `pixel_size()`, the
  one you draw in. `mouse_logical_position()` is in the unit of
  `logical_size()`.
- **The place of a click is in its event.** By the end of the step, the mouse
  can be somewhere else.
- **Buttons answer like keys:** `mouse_button_is_down()`,
  `mouse_button_presses_this_step()` and so on.
- **Wheel.** 1.0 is one notch. A positive y is *away* from the user, the
  opposite sense of the positions, and a positive x is to the right. A setting
  of the system ("natural scrolling") can turn both around. A touchpad and a
  fine wheel send fractions: add them up, and never round each one.
- **The wheel is promised only while the window has the keyboard and the mouse
  is over it.** In any other case, the system decides whether it comes here.

## Move a character

```cpp
#include <numbers>

#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/platform/input/input.hpp>

// Down now, or tapped and let go inside this step.
bool wants(const glintfx::gltfx_input &input, glintfx::gltfx_physical_key key) {
    return input.key_is_down(key) || input.key_presses_this_step(key) > 0;
}

// Call it from on_frame, with the tick's own elapsed.
void walk(glintfx::gltfx_vec2_world &position, const glintfx::gltfx_input &input,
          glintfx::gltfx_duration elapsed) {
    using enum glintfx::gltfx_physical_key;
    double right = 0.0;
    double down = 0.0;
    if (wants(input, letter_d) || wants(input, arrow_right)) {
        right += 1.0;
    }
    if (wants(input, letter_a) || wants(input, arrow_left)) {
        right -= 1.0;
    }
    if (wants(input, letter_s) || wants(input, arrow_down)) {
        down += 1.0;
    }
    if (wants(input, letter_w) || wants(input, arrow_up)) {
        down -= 1.0;
    }
    if (right != 0.0 && down != 0.0) { // a diagonal is not faster than a straight line
        right *= std::numbers::sqrt2 / 2.0;
        down *= std::numbers::sqrt2 / 2.0;
    }
    constexpr double k_pixels_per_second = 120.0;
    const double distance = k_pixels_per_second * glintfx::gltfx_duration_to_seconds(elapsed);
    position.x += right * distance;
    position.y += down * distance;
}
```

The distance comes from the time that passed, so the character walks at the
same speed at every frame rate.

[`examples/walk`](https://github.com/petrinhu/GlintFx/tree/main/examples/walk)
is this lesson as a program you can build and run: a square that walks with
W, A, S and D or with the arrows, until you press Escape. Continuous
integration builds that program; it does not build the code on this page.

## Drag and drop

Follow the events, in order. Each one has the place of the mouse at its own
moment; `mouse_pixel_position()` has only the last place of the step.

```cpp
#include <glintfx/core/vec2.hpp>
#include <glintfx/platform/input/input.hpp>

// Yours. With nothing in the hand, drop() and put_back() must do nothing:
// a click on an empty place gets there too.
void grab(glintfx::gltfx_vec2_screen pixel);
void drop(glintfx::gltfx_vec2_screen pixel);
void put_back();

void drag_and_drop(const glintfx::gltfx_input &input) {
    using enum glintfx::gltfx_input_event_kind;
    for (const glintfx::gltfx_input_event &event : input.events()) {
        if (event.kind == events_lost) {
            put_back();
        }
        if (event.mouse_button != glintfx::gltfx_mouse_button::left) {
            continue;
        }
        if (event.kind == mouse_button_pressed) {
            grab(event.mouse_pixel_position);
        }
        if (event.kind == mouse_button_released) {
            if (event.canceled) {
                put_back();
            } else {
                drop(event.mouse_pixel_position);
            }
        }
    }
}
```

- **`canceled`** means that the user did not let go: the window lost the
  keyboard or the mouse, or the device is gone.
- **`events_lost`** means that memory ran out and the rest of the list is
  missing. The release can be among what is missing, so the piece goes back.
- **Outside the window.** While a button pressed inside is held, the mouse is
  followed outside the window too. Its position can be negative, and
  `mouse_exited` comes only after the last button is let go.

To draw the piece under the mouse while it is held, `mouse_pixel_position()`
is enough.

## Answer a shortcut

```cpp
#include <glintfx/platform/input/input.hpp>

void next_tab(); // yours

void answer_shortcuts(const glintfx::gltfx_input &input) {
    constexpr glintfx::gltfx_held_modifiers only_control{.control = true};
    for (const glintfx::gltfx_input_event &event : input.events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::key_pressed &&
            event.physical_key == glintfx::gltfx_physical_key::tab_key &&
            glintfx::gltfx_held_modifiers_of(event) == only_control) {
            next_tab();
        }
    }
}
```

Ask the event, and not `input.held_modifiers()`: by the end of the step, the
user may have let go of Ctrl. Comparing the whole value asks for Ctrl alone,
so Ctrl+Shift+Tab stays free for something else.

**Do not build a shortcut on a letter yet.** `letter_z` is a place. On a
French keyboard that place prints W, and on a German one it prints Y, so
Ctrl+`letter_z` is Ctrl+W for one user and Ctrl+Y for the other, and neither
asked to undo. Prefer keys that print no letter, such as the function keys,
the arrows, Enter and Tab, or let the player choose the key.

On a keyboard that has AltGr, that key is `right_alt` and counts as `alt`:
typing "@" can look like Alt plus a key. For a shortcut with the left Alt
only, test `0x04` in `event.held_modifier_keys`.

## Let the player choose the keys

```cpp
#include <cstdint>
#include <optional>
#include <utility>

#include <glintfx/platform/input/input.hpp>

// The key the player just pressed on the settings screen, if it can be used.
std::optional<glintfx::gltfx_physical_key> chosen_key(const glintfx::gltfx_input &input) {
    for (const glintfx::gltfx_input_event &event : input.events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::key_pressed &&
            event.physical_key != glintfx::gltfx_physical_key::unknown) {
            return event.physical_key;
        }
    }
    return std::nullopt;
}

// What to write in the settings file, and how to read it back.
std::uint16_t number_to_save(glintfx::gltfx_physical_key key) { return std::to_underlying(key); }
glintfx::gltfx_physical_key key_of_number(std::uint16_t number) {
    return static_cast<glintfx::gltfx_physical_key>(number);
}
```

- **Save the number.** It is the same on every system, and it is never reused.
  `native_code` differs between systems.
- **Refuse `unknown`.** Every key this library has no name for arrives as
  `unknown`, so the number would not say which one the player chose. Such a key
  may also get a name in a later version.
- **`gltfx_physical_key_name(key)` is for logs.** It gives the English name of
  the place ("letter_a"), not what is printed on the key, and no function
  reads the name back.

## When the answers change

Every answer is about the last step that closed. Nothing changes between two
closes, so you can ask the same question many times in a frame and get the
same answer. The one exception is `mouse_button_count()`, which asks the
system at each call.

| Your window | When its step closes |
|---|---|
| has an open `gltfx_loop` | Once, at the end of that loop's own `step()`, and nowhere else. `run()` calls `step()` for you. |
| has no loop | Once per `display.pump_events()` you call, and once per `step()` of another window's loop on the same display. If that is more than once per frame, read the input after each one: the next close replaces the counts and the events. |

- **Read the input in `on_frame`, not in `on_render`.** `on_render` does not
  run while the window is hidden, and the next step replaces what you did not
  read.
- **What arrives between two closes waits for the next one, and comes once.**
  Each event arrives in the order the library received it. A `step()` that
  fails closes nothing.
- **Moves in a row may arrive as one `mouse_moved`**, with the exact last
  position.
- **`events()` is memory of the library.** It is good until the next step
  closes: copy the events you keep, and never keep the list.
- **The input lives as long as its window.** The reference that
  `window.input()` gives stays good when you move the `gltfx_window`. It ends
  when the window is destroyed, or when you assign another window to the same
  variable.
- **Use one thread.** Open the window, call `step()` or `pump_events()`, and
  read the input, all from the same thread. To use the input on another
  thread, copy the events and hand over the copy.

## Receive each event in a callback

`run()` can also hand you the events one by one, through `on_event`:

```cpp
#include <glintfx/core/err.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/loop/loop_bind.hpp>

struct game {
    bool ended = false;

    void on_event(const glintfx::gltfx_input_event &event) noexcept {
        if (event.kind == glintfx::gltfx_input_event_kind::key_pressed &&
            event.physical_key == glintfx::gltfx_physical_key::escape_key) {
            ended = true;
        }
    }
    bool on_frame(const glintfx::gltfx_frame_tick & /*tick*/) noexcept { return !ended; }
    void on_render(const glintfx::gltfx_frame_tick & /*tick*/) noexcept { /* draw here */ }
};

glintfx::gltfx_rslt<void> play(glintfx::gltfx_loop &loop, game &my_game) {
    return loop.run(
        glintfx::gltfx_bind_loop_callbacks<&game::on_frame, &game::on_render, &game::on_event>(
            my_game));
}
```

`gltfx_bind_loop_callbacks` makes the callbacks out of an object and its
methods. The object stays yours, and it must live until `run()` returns. With
the plain functions of the [Main Loop](API-Main-Loop) page, the same callback is
`void on_event(void *context, const glintfx::gltfx_input_event &event) noexcept`.

- `run()` calls `on_event` once per event of this window, in order, and all of
  them before `on_frame`.
- They are the same events as `window.input().events()`. Handle each one in one
  place only.
- While `on_event` runs, `window.input()` already answers for the end of the
  step. What was true at the moment of the event is in the event.
- The event is good during the call. Copy what you keep.
- `on_event` returns nothing. To end the loop, remember it and return `false`
  from `on_frame`, as above.
- Do not call `step()` from inside it: some events would never reach it.
- The method must be `noexcept` and return `void`. If it is not, your program
  does not compile.

## When the user goes to another window

- **Nothing stays down.** Every key and every button held is released first,
  with `canceled` true, and `focus_lost` comes after. A character does not go
  on walking alone.
- **When the user comes back,** Shift, Ctrl, Alt and Super already held are
  down from `focus_gained` on, with no press. Any other key already held is
  ignored until the user lets it go and presses it again.
- **So presses and releases may not pair.** Ask `key_is_down()`, and do not
  keep your own list of held keys.
- **To know whether the user let go, or lost it,** compare two counts:
  `input.mouse_button_releases_this_step(button) > input.mouse_button_canceled_releases_this_step(button)`
  is the user letting go.
- **To pause, ask `window.state(glintfx::gltfx_window_state_bit::active)`:**
  whether the system shows the window as the one in use. `input.has_focus()`
  says whether keys come to the window, and it is always false on a Linux
  system with no keyboard.
- **The mouse does not wait for the keyboard.** It enters, moves, clicks and
  exits while `has_focus()` is false too. The click that brings the window to
  the front arrives like any other, when the system sends it. Without the
  keyboard the window does not know the modifiers: Ctrl held during such a
  click shows as not held.

## While you load

Go on calling `display.pump_events()` during any long work, about as often as
you would draw a frame:

```cpp
#include <span>
#include <string_view>

#include <glintfx/platform/window/display.hpp>

void load_file(std::string_view name); // yours

bool load_level(glintfx::gltfx_display &display, std::span<const std::string_view> names) {
    for (const std::string_view name : names) {
        load_file(name);
        if (display.pump_events().has_error()) {
            return false; // the connection is gone: save, and leave
        }
    }
    return true;
}
```

- **Why.** On Windows, a program that reads nothing for some seconds is shown
  as not responding. On Linux, the compositor (the program that draws every
  window on the screen) can close the connection of your program. With a fast
  mouse, a fraction of a second can be enough.
- **What the user pressed meanwhile** waits for the loop's next `step()`, and
  comes once. Skip the input of that step if it should not count. With no loop,
  each call replaces the input of the one before.
- **When `pump_events()` fails,** the connection is gone, and the windows with
  it. `step()` and `run()` fail too. Do not count on `display.is_open()`: it
  may still answer true. Your program goes on running, so you can still save.

## Every name

### `gltfx_input`

[`input.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/platform/input/input.hpp).
You never make one: `window.input()` gives it. A window with no keyboard and
no mouse opens too, and then nothing is down and nothing is counted. `unknown`,
`none` and any value that no key and no button has answer false or zero.

| Name | Effect |
|---|---|
| `input.has_focus()` | Whether keys come to this window. |
| `input.key_is_down(key)` | Whether the key is down at the end of the step. |
| `input.key_presses_this_step(key)` | How many times the key was pressed in the step, repeats left out. |
| `input.key_releases_this_step(key)` | How many times it was released, canceled releases included. |
| `input.key_canceled_releases_this_step(key)` | How many of those releases were canceled. |
| `input.held_modifiers()` | Which of Shift, Ctrl, Alt and Super are held at the end of the step. |
| `input.mouse_button_is_down(button)` | Whether the button is down at the end of the step. |
| `input.mouse_button_presses_this_step(button)` | How many times the button was pressed in the step. |
| `input.mouse_button_releases_this_step(button)` | How many times it was released, canceled releases included. |
| `input.mouse_button_canceled_releases_this_step(button)` | How many of those releases were canceled. |
| `input.mouse_button_count()` | How many buttons the mouse has, as a `gltfx_rslt<std::uint32_t>`. Zero is "no mouse". Refused with `unsupported` on every Wayland system, because the system does not say. |
| `input.mouse_is_inside_window()` | Whether the mouse is over the window. Stays true while a button pressed inside is held, even with the mouse outside. |
| `input.mouse_pixel_position()` | The last position known, in pixels. (0, 0) before the mouse first enters. |
| `input.mouse_logical_position()` | The same position, in the unit of `logical_size()`. |
| `input.wheel_notches_this_step()` | The sum of the wheel in the step, in notches, with fractions. |
| `input.events()` | The events of the step, in order, as a `std::span<const gltfx_input_event>`. |

### `gltfx_input_event`

[`input_event.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/platform/input/input_event.hpp).
A plain value: copy it freely. Its size may change before version 1.0, so
build your program again with each new version.

| Field | Meaning |
|---|---|
| `sequence` | Grows along one window. It never repeats and never goes back, and it skips the numbers of lost events. |
| `received_at` | When the library read the event, on the clock of `gltfx_now()`. It is not the moment of the finger: events that waited during a slow frame carry almost the same time. |
| `kind` | What happened (next table). |
| `physical_key` | Which key, by its place. |
| `mouse_button` | Which button. |
| `held_modifier_keys` | One bit per modifier key held after this event: `left_control` 0x01, `left_shift` 0x02, `left_alt` 0x04, `left_super` 0x08, then the right ones, 0x10 to 0x80. `gltfx_held_modifiers_of(event)` reads it for you. |
| `canceled` | A release the user did not make. |
| `native_code` | The system's own code for the key or the button. It differs between systems, and a release can come with zero here. |
| `mouse_pixel_position`, `mouse_logical_position` | Where the mouse was at this event, or last was. |
| `wheel_notches` | How far the wheel turned. |

### `gltfx_input_event_kind`

More kinds will come. Ignore a kind you do not know, and give every `switch` a
`default`. Every event carries `sequence`, `received_at`, `held_modifier_keys`
and the two positions. A field that its kind does not list is zero.

| Kind | What happened | Fields of its own |
|---|---|---|
| `unknown` | Nothing: the kind of an empty `gltfx_input_event{}`. | none |
| `key_pressed` | A key went down. | `physical_key`, `native_code` |
| `key_released` | A key went up, or was released for you. | `physical_key`, `native_code`, `canceled` |
| `key_repeated` | A key is still held. It comes at the rate the user chose in the system, at most once per key in a step, and never for a modifier. With several keys held, count on it only for the last one pressed. | `physical_key`, `native_code` |
| `focus_gained`, `focus_lost` | The window got the keyboard, or lost it. | none |
| `mouse_entered`, `mouse_exited` | The mouse came over the window, or left it. | none |
| `mouse_moved` | The mouse moved. | none: the positions are in every event |
| `mouse_button_pressed` | A button went down. | `mouse_button`, `native_code` |
| `mouse_button_released` | A button went up, or was released for you. | `mouse_button`, `native_code`, `canceled` |
| `wheel_scrolled` | The wheel turned. | `wheel_notches` |
| `events_lost` | Memory ran out, and the rest of the events of the step are missing. Always the last one in the list. The state and the counts are still right: read them again. | none |

### `gltfx_mouse_button`

`left`, `middle`, `right`, `side_1` and `side_2` mean the same on every system.
The two side buttons are usually "back" and "forward". Buttons 6 to 32 have a
number and no name: where the system reports them, they arrive as
`static_cast<glintfx::gltfx_mouse_button>(6)` and so on, and the queries answer
for them. Which button gets which of these numbers is up to the system. `none`
is a button with no number at all.

### `gltfx_held_modifiers`

`shift`, `control`, `alt` and `super`, each true or false, left and right
together. It goes by the place of the key, and never by Caps Lock. `super` is
the key with the logo of the system, such as the Windows key.

### `gltfx_physical_key`

[`physical_key.hpp`](https://github.com/petrinhu/GlintFx/blob/main/include/glintfx/platform/input/physical_key.hpp)
has the full list, with the number of each key.

| Keys | Names |
|---|---|
| Letters and digits | `letter_a` to `letter_z`, `digit_0` to `digit_9` |
| Arrows | `arrow_up`, `arrow_down`, `arrow_left`, `arrow_right` |
| Function keys | `f1` to `f24` |
| Modifiers | `left_shift`, `left_control`, `left_alt`, `left_super`, and the same four with `right_` |
| Keypad | `keypad_0` to `keypad_9`, `keypad_enter`, `keypad_plus` and the others |
| Everything else with a name on a United States keyboard | ends in `_key`: `space_key`, `enter_key`, `escape_key`, `tab_key`, `backspace_key`, `comma_key` and so on |
| Keys that only some countries have | `non_us_backslash_key`, `international_1` to `international_6`, `language_1` to `language_5` |
| A key with no name here | `unknown`, with the system's code in `native_code` |

On Windows, the system reports only the release of `print_screen_key`,
`language_1` and `language_2`, so their press and their release arrive
together, and `language_5` never arrives.

## What this page does not cover, stated so it is not assumed

- **The letter printed on a key.** Which key prints Z needs the layout of the
  keyboard, and this library does not read it yet. Until it does, a shortcut by
  letter, such as Ctrl+Z to undo, lands on the wrong key on a French or a German
  keyboard.
- **Typed text.** There is no event for a typed character, so you cannot write a
  text field with this page. That needs the layout too.
- **Gamepads.** No event and no query.
- **The mouse pointer itself.** Nothing here changes its picture, hides it, or
  keeps it inside the window.
- **The number of mouse buttons on Linux.** Wayland does not say it, so
  `mouse_button_count()` is refused there.
- **On Windows, `step()` and `pump_events()` may not return while the user moves
  or resizes the window,** or has the menu of the window open (Alt+Space). Your
  program stands still until the user is done. On Windows, no key is left stuck
  by it.
- **On some Linux desktops, a key let go while the user moves the window stays
  down.** KDE Plasma is one: it does not tell the window about that key.
  `key_is_down()` stays true until the key is pressed and let go again, or the
  window loses the keyboard. That first press may not arrive. The library cannot
  see the difference, and does not guess.
- **On Windows, a keyboard unplugged with a key held may leave that key down,**
  until it is pressed and let go again, or the window loses the keyboard. A mouse
  unplugged with a button held may do the same. On Linux, they are released.
- **Two more limits on Windows.** AltGr already held when the window gets the
  keyboard may show `left_control` down too, until AltGr is let go. Shift held
  while a number of the keypad is pressed, with Num Lock on, may give a release
  of Shift, and then a press, that the user did not make.

## What is proven live, and what is only declared

What a step holds, the order of the events and what a change of window releases
are decided by code that knows no operating system, and tests run that code
without a window. The key and button codes of each system are checked the same
way, one by one.

On top of that, one test program, `input_parity_test`, is built from the same
questions on both systems and uses the public API alone: on Linux inside an
isolated container, against a real compositor, and on Windows against a real
desktop. A program presses the keys and moves the mouse. On both systems it
asks that:

- a short tap is counted, and the key is up at the end of the step;
- two keys can be down at the same time;
- going to another window releases the held key;
- a Shift held while the window changes is down, with no press;
- each window gets only its own input, and closes its step when
  ["When the answers change"](#when-the-answers-change) says;
- `on_event` runs before `on_frame`, and the counts and the events agree;
- the mouse moves in the window as far as it was moved;
- a drag out of the window keeps the mouse "inside" until the button is let go.

That program does not turn the wheel, and does not click on a window that lacks
the keyboard. Each system has a test of its own for these two.

**Only declared. Nobody has measured these yet:**

- a keyboard and a mouse in a real hand: in every test, a program sends the
  input;
- the mouse arrow over the window: the screenshots the tests take of `walk`, on
  Linux and on Windows, have no arrow in them, and no person has run `walk` to
  look at it yet;
- the wait of `step()` on Windows while the user moves the window, and how long
  it lasts;
- how long a Linux compositor lets a program go without reading before it closes
  the connection: it depends on the compositor and on the mouse;
- on Linux, a second seat (a seat is the keyboard and the mouse of one person),
  since only the first one is read, and a seat that appears after
  `gltfx_display::open()`.

## Minimal working example

A square that walks with the arrows, jumps to the place you click, and goes away
when you press Escape: state, events and counts, one of each.

```cpp
#include <utility>

#include <glintfx/core/time.hpp>
#include <glintfx/draw2d/frame_2d_desc.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/renderer_2d_desc.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/gl/gfx_option.hpp>
#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/loop/loop_bind.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

namespace {

struct game {
    const glintfx::gltfx_input &input;
    glintfx::gltfx_renderer_2d &renderer;
    double x = 100.0;
    double y = 100.0;
    bool drawing_failed = false;

    bool on_frame(const glintfx::gltfx_frame_tick &tick) noexcept {
        using enum glintfx::gltfx_physical_key;

        // State: walk while an arrow is down, 200 pixels per second.
        const double distance = 200.0 * glintfx::gltfx_duration_to_seconds(tick.elapsed);
        if (input.key_is_down(arrow_right)) {
            x += distance;
        }
        if (input.key_is_down(arrow_left)) {
            x -= distance;
        }
        if (input.key_is_down(arrow_down)) {
            y += distance;
        }
        if (input.key_is_down(arrow_up)) {
            y -= distance;
        }

        // Events: go to the place of each click.
        for (const glintfx::gltfx_input_event &event : input.events()) {
            if (event.kind == glintfx::gltfx_input_event_kind::mouse_button_pressed &&
                event.mouse_button == glintfx::gltfx_mouse_button::left) {
                x = event.mouse_pixel_position.x;
                y = event.mouse_pixel_position.y;
            }
        }

        // Counts: one press of Escape ends the program.
        return !drawing_failed && input.key_presses_this_step(escape_key) == 0;
    }

    void on_render(const glintfx::gltfx_frame_tick & /*tick*/) noexcept {
        renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
        renderer.fill_rect({{x, y}, {40.0, 40.0}}, {0.2F, 0.7F, 1.0F, 1.0F});
        drawing_failed = renderer.finish_frame().has_error();
    }
};

} // namespace

int main() {
    auto display_result = glintfx::gltfx_display::open();
    if (!display_result.has_value()) {
        return 1;
    }
    glintfx::gltfx_display display = std::move(display_result.value());

    glintfx::gltfx_window_desc window_desc{};
    window_desc.title = "Hello, glintfx input";
    window_desc.application_id = "com.example.hello_input";
    window_desc.logical_size = {800, 600};

    auto window_result = glintfx::gltfx_window::open(display, window_desc);
    if (!window_result.has_value()) {
        return 1;
    }
    glintfx::gltfx_window window = std::move(window_result.value());

    glintfx::gltfx_gfx_option_entry vsync_on{.id = glintfx::gltfx_gfx_option::vsync, .value = 1};
    glintfx::gltfx_gl_context_desc context_desc{.options = &vsync_on, .option_count = 1};
    auto context_result = glintfx::gltfx_gl_context::open(window, context_desc);
    if (!context_result.has_value()) {
        return 1;
    }
    glintfx::gltfx_gl_context context = std::move(context_result.value());

    auto renderer_result =
        glintfx::gltfx_renderer_2d::open(context, glintfx::gltfx_renderer_2d_desc{});
    if (!renderer_result.has_value()) {
        return 1;
    }
    glintfx::gltfx_renderer_2d renderer = std::move(renderer_result.value());

    auto loop_result = glintfx::gltfx_loop::open(display, window, context);
    if (!loop_result.has_value()) {
        return 1;
    }
    glintfx::gltfx_loop loop = std::move(loop_result.value());

    game my_game{.input = window.input(), .renderer = renderer};
    auto run_result =
        loop.run(glintfx::gltfx_bind_loop_callbacks<&game::on_frame, &game::on_render>(my_game));
    return run_result.has_value() ? 0 : 1;
}
```

## See also

- [API Reference: Main Loop](API-Main-Loop) - the step that renews the input, and
  `on_event` among the other callbacks.
- [API Reference: Window and Display](API-Window-and-Display) - opening the window
  the input belongs to, and `pump_events()`.
- [API Reference: Draw 2D](API-Draw-2D) - drawing what the input moves.
- [API Reference: Core](API-Core) - the error-handling pattern, the positions and
  the time used on this page.
