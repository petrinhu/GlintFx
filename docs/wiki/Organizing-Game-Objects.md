# Organizing game objects

> **Status: a draft written before the code.** This page describes the app module, `glintfx/app/`, and was written before the module existed. Every version tag from `v0.15.0.0` on has the module, and it is not yet called stable: its names and signatures can still change. Each name the module adds is marked *from `v0.15.0.0` on* where it first appears. The page has not been checked line by line against the module's headers, and no test builds or runs its examples yet: where the two differ, the headers are right. The object pool in [Pointing at an object that can go away](#pointing-at-an-object-that-can-go-away) needs only the C++ standard library, so it compiles and runs today. Everything else the page uses (time, the fixed step, input, drawing, textures and PNG files) exists today. The table at the end lists both.

## The idea

GlintFx opens the window, the graphics context and the 2D renderer, runs the frames, and closes everything at the end. Your game is an object of your own, a struct or a class, with a few methods that GlintFx calls at known moments. GlintFx has no list of your objects, and it asks for no base class, no registration and no entity-component system: the objects are plain C++, organized the way your game needs.

The call that runs everything is `gltfx_run_app(desc, callbacks)` (*from `v0.15.0.0` on*). `desc`, a `gltfx_app_desc`, says what to open and the color of the background; only the window needs filling in. `callbacks` says which of your methods to call. The call returns a `gltfx_rslt<int>`, the result type of every call that can fail in GlintFx (see [API reference: Core](API-Core#error-handling)): the code your game gave to `quit()`, or the error that stopped the run. A program can have only one run active at a time; [The order of a run](#the-order-of-a-run) says what happens to a second call.

## What GlintFx calls, and when

| Method | Required | When GlintFx calls it | What belongs there |
|---|---|---|---|
| `on_start(app)`, which returns `gltfx_rslt<void>` | no | once, after the window, the context and the renderer are open | loading images and levels, reserving memory; return an error to stop before the first frame |
| `on_event(app, event)` | no | once for each input event of the step, in the order received, before `on_frame` | what must not be missed: a key press, a click and its position, a request to quit |
| `on_frame(app, tick)` | yes | once per step | every change to the game: movement, rules, collisions, objects that come and go |
| `on_render(app, tick)` | yes | after `on_frame`, only when there is an image to show | drawing the game as it is; never changing it, because this call can be skipped |
| `on_stop(app)` | no | once at the end, whenever `on_start` was reached, even if it failed | releasing what the renderer made: textures and atlases |

`app` is a `gltfx_app` (*from `v0.15.0.0` on*). It gives you `window()`, `context()` and `renderer()`, and it ends the run with `quit(code)` or `fail(error)`. The `app` itself is valid only while your method runs: use it inside the call, and never keep it in an object. The window, the context and the renderer it returns belong to the run, not to your game, and GlintFx closes them when the run ends, after `on_stop` returns. Never move them (with `std::move`, for example), and never keep a reference to them after `on_stop` returns.

All five methods are `noexcept`. An exception that leaves one of them ends the program (`std::terminate`), so a method that can fail returns its error or passes it to `app.fail()`.

`gltfx_bind_app_callbacks(game)` (*from `v0.15.0.0` on*) connects the methods your struct has; `on_start`, `on_event` and `on_stop` are optional. A method with one of these names and the wrong form, or without `noexcept`, will not compile. A misspelled name is another matter: to the compiler, `on_evnet` is just one more method, and GlintFx never calls it. The explicit form, shown after the first game, turns that mistake into a compile error too.

## The order of a run

A run goes like this:

1. GlintFx opens the display, the window, the graphics context, the renderer and the frame loop. If one of them fails, none of your methods runs, what was opened is closed, and `gltfx_run_app()` returns that error.
2. It calls `on_start`.
3. Then, at each step: `on_event` for each event of the step, `on_frame`, and `on_render` when there is an image to show. Before `on_render`, GlintFx paints the image with the background color, unless `desc.paint_background` is `false`. After `on_render`, GlintFx shows the image: you never present it yourself. The window does not appear when GlintFx opens it in step 1: it appears when GlintFx shows the first image.
4. The run ends at the first of these, and that first one also decides what the run returns: a method calls `app.quit(code)` or `app.fail(error)`, `on_start` returns an error, or the user closes the window.
   - After `quit()`, or when the user closes the window, the step in progress still ends whole: the events left in it, `on_frame`, `on_render` and showing the image.
   - After `fail()`, or an error of the frame loop or of showing the image, none of your methods runs again in that step, and an image already drawn is still shown.
   - A `quit()` or a `fail()` inside `on_start` stops before the first frame, as an error returned by `on_start` does.
5. It calls `on_stop`, and then closes everything in the reverse order.

`gltfx_run_app()` returns the code given to `quit()`, 0 when the user closed the window, or the error that stopped the run. Everything runs on the thread that called it. Only one run can be active in a program at a time. A second call made while a run is active, from inside one of your methods or from another thread, is refused before it opens anything or calls a method: it returns an `invalid_argument` error whose `rejected_value()` is `"running"`, and the active run goes on. A game that was handed over to the refused call is still destroyed, once (see [Handing the game over](#handing-the-game-over-and-the-ready-made-main)).

The background is dark gray unless `desc.background_color` says otherwise, and a frame in which your game draws nothing shows it, the same on every system. In `on_render`, `begin_frame({.clear_color = std::nullopt})` draws on the background, and a `clear_color` of your own paints over it; `begin_frame({})` clears to black, the default of `gltfx_frame_2d_desc`. A game that paints every pixel itself can set `desc.paint_background` to `false`: the image is then the game's alone. A frame in which the game draws nothing can then be refused, depending on the system, as with the frame loop, and a refused frame ends the run as if the game had called `app.fail()` with that error. A frame in which the game draws is shown, the first one included, and clearing the image counts as drawing: `begin_frame({})` is enough.

## A first game: one object

A game object is a struct with its state, a method that changes the state and a method that draws it. The game is a struct too: it owns its objects and passes on to them what GlintFx asks.

```cpp
#include <optional>
#include <glintfx/app/app_bind.hpp>
#include <glintfx/platform/input/input.hpp> // gltfx_input: what the keys are doing

// One game object: its state, how it changes, and how it is drawn.
struct square {
    glintfx::gltfx_vec2_world center{320.0, 240.0}; // in pixels of the window's image
    double speed = 200.0;                            // pixels per second, at any frame rate

    void update(const glintfx::gltfx_input &input, double seconds) noexcept {
        using enum glintfx::gltfx_physical_key;
        // Down at the end of the step, or pressed during it: a quick tap still counts.
        const auto held = [&input](glintfx::gltfx_physical_key key) noexcept {
            return (input.key_is_down(key) || input.key_presses_this_step(key) > 0) ? 1.0 : 0.0;
        };
        center.x += (held(arrow_right) - held(arrow_left)) * speed * seconds;
        center.y += (held(arrow_down) - held(arrow_up)) * speed * seconds;
    }

    void draw(glintfx::gltfx_renderer_2d &renderer) const noexcept {
        renderer.fill_rect({{center.x - 16.0, center.y - 16.0}, {32.0, 32.0}},
                           {0.2F, 0.8F, 0.3F, 1.0F});
    }
};

// The game owns its objects. glintfx calls these methods.
struct first_game {
    square player;

    void on_event(glintfx::gltfx_app &app, const glintfx::gltfx_input_event &event) noexcept {
        if (event.kind == glintfx::gltfx_input_event_kind::key_pressed &&
            event.physical_key == glintfx::gltfx_physical_key::escape_key) {
            app.quit(); // this step still ends whole, then on_stop runs; the run returns 0
        }
    }

    void on_frame(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &tick) noexcept {
        player.update(app.window().input(), glintfx::gltfx_duration_to_seconds(tick.elapsed));
    }

    void on_render(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &) noexcept {
        glintfx::gltfx_renderer_2d &renderer = app.renderer();
        renderer.begin_frame({.clear_color = std::nullopt}); // draw on the background
        player.draw(renderer);
        if (const auto finished = renderer.finish_frame(); finished.has_error()) {
            app.fail(finished.err());
        }
    }
};

int main() {
    first_game game;
    const glintfx::gltfx_app_desc desc{.window = {.title = "First game",
                                                  .application_id = "org.example.first_game",
                                                  .logical_size = {640, 480}},
                                       .background_color = {0.1F, 0.1F, 0.15F, 1.0F}};
    const glintfx::gltfx_rslt<int> ran =
        glintfx::gltfx_run_app(desc, glintfx::gltfx_bind_app_callbacks(game));
    return ran.has_value() ? ran.value() : 1;
}
```

- Positions are in pixels of the window's image, whose size `app.window().pixel_size()` gives. With no transform, that is the unit the renderer draws in.
- Movement is multiplied by the real time since the previous step, `tick.elapsed`, so the speed is the same at any frame rate. That time is never more than a quarter of a second (`k_gltfx_max_frame_elapsed`), so a long pause, such as a stop in the debugger, does not make objects jump across the screen.
- There are two ways to read input, and the example uses both. An event in `on_event` is for what must not be lost, like the Escape key. The state of the keys, read in `on_frame` through `app.window().input()`, is for what lasts, like a held arrow key. `key_is_down()` answers for the end of the step; adding `key_presses_this_step()` also counts a tap shorter than one step.
- `gltfx_bind_app_callbacks(game)` leaves the game yours. It is a local variable of `main()`, and it is still alive after `gltfx_run_app()` returns, as your methods left it.
- GlintFx paints each frame with `desc.background_color` before `on_render`, and `begin_frame({.clear_color = std::nullopt})` draws the square on it.

### Naming the methods one by one

`gltfx_bind_app_callbacks(game)` finds the methods by their names. To have the compiler check the names as well, list the methods in a `gltfx_app_methods` (*from `v0.15.0.0` on*), the explicit form. It takes the place of the call in `main()` above:

```cpp
constexpr glintfx::gltfx_app_methods<first_game> methods{
    .on_frame = &first_game::on_frame,
    .on_render = &first_game::on_render,
    .on_event = &first_game::on_event,
};

const glintfx::gltfx_rslt<int> ran = glintfx::gltfx_run_app(
    desc, glintfx::gltfx_bind_app_callbacks<methods>(game));
```

Each name in the list must be a method of your struct, and each field must be named after one of the methods GlintFx calls, or the program does not compile. That is how a method named `on_evnet` by mistake is caught: the list asks for `&first_game::on_event`, and the struct has no such method. Each field also takes only the exact form of its method. The optional methods you leave out are not called. `gltfx_adopt_app_callbacks()` (*from `v0.15.0.0` on*) takes the same explicit form.

## Many objects

Keep one container per kind of object, and write the order of the work once, in `on_frame`: update every object, then remove the finished ones, and let `on_render` draw what is left. Nothing else decides that order for you, so it is always the order you read in your code.

Ask for memory once, at the start, and not at every frame. The methods are `noexcept`: an allocation that fails throws, and an exception inside one of them ends the program. The simplest way is a fixed number of places, made together with the game, as below. When no fixed limit fits, use a `std::vector` and call `reserve()` in `on_start`, inside `try` and `catch`, returning an `out_of_memory` error when it fails; after that, `push_back()` asks for no memory while `size()` is below `capacity()`.

```cpp
#include <algorithm>
#include <array>
#include <cstddef>
#include <glintfx/app/app_bind.hpp>

// A ball that bounces off the edges of the window and goes away after a few seconds.
struct ball {
    glintfx::gltfx_vec2_world center{};
    glintfx::gltfx_vec2_world velocity{}; // pixels per second
    double seconds_left = 0.0;

    void update(double seconds, glintfx::gltfx_window_size area) noexcept {
        const double right = static_cast<double>(area.width);
        const double bottom = static_cast<double>(area.height);
        center.x += velocity.x * seconds;
        center.y += velocity.y * seconds;
        if (center.x < 0.0 || center.x > right) {
            center.x = std::clamp(center.x, 0.0, right);
            velocity.x = -velocity.x;
        }
        if (center.y < 0.0 || center.y > bottom) {
            center.y = std::clamp(center.y, 0.0, bottom);
            velocity.y = -velocity.y;
        }
        seconds_left -= seconds;
    }

    [[nodiscard]] bool done() const noexcept { return seconds_left <= 0.0; }

    void draw(glintfx::gltfx_renderer_2d &renderer) const noexcept {
        renderer.fill_ellipse({.center = center, .radius_x = 8.0, .radius_y = 8.0},
                              {0.9F, 0.6F, 0.1F, 1.0F});
    }
};

struct bouncing_balls {
    // Every place is made with the game: nothing asks for memory while it runs.
    std::array<ball, 256> balls{};
    std::size_t count = 0;

    void on_event(glintfx::gltfx_app &, const glintfx::gltfx_input_event &event) noexcept {
        if (event.kind != glintfx::gltfx_input_event_kind::mouse_button_pressed ||
            event.mouse_button != glintfx::gltfx_mouse_button::left || count == balls.size()) {
            return;
        }
        // The click carries its own position, in the pixels the drawing uses.
        const double direction = (count % 2 == 0) ? 1.0 : -1.0;
        balls[count] = ball{.center = {static_cast<double>(event.mouse_pixel_position.x),
                                       static_cast<double>(event.mouse_pixel_position.y)},
                            .velocity = {150.0 * direction, -120.0},
                            .seconds_left = 5.0};
        ++count;
    }

    void on_frame(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &tick) noexcept {
        const double seconds = glintfx::gltfx_duration_to_seconds(tick.elapsed);
        const glintfx::gltfx_window_size area = app.window().pixel_size();
        for (std::size_t i = 0; i < count; ++i) {
            balls[i].update(seconds, area);
        }
        // Remove the finished balls after the update, never in the middle of it. The last ball
        // takes the free place: the order changes, and nothing is moved twice.
        for (std::size_t i = 0; i < count;) {
            if (balls[i].done()) {
                balls[i] = balls[count - 1];
                --count;
            } else {
                ++i;
            }
        }
    }

    void on_render(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &) noexcept {
        glintfx::gltfx_renderer_2d &renderer = app.renderer();
        renderer.begin_frame({});
        for (std::size_t i = 0; i < count; ++i) {
            balls[i].draw(renderer);
        }
        if (const auto finished = renderer.finish_frame(); finished.has_error()) {
            app.fail(finished.err());
        }
    }
};

int main() {
    bouncing_balls game;
    const glintfx::gltfx_app_desc desc{.window = {.title = "Bouncing balls",
                                                  .application_id = "org.example.bouncing_balls",
                                                  .logical_size = {640, 480}}};
    const glintfx::gltfx_rslt<int> ran =
        glintfx::gltfx_run_app(desc, glintfx::gltfx_bind_app_callbacks(game));
    return ran.has_value() ? ran.value() : 1;
}
```

- The finished balls are removed after the update loop, never in the middle of it. The last ball takes the free place, which is fast but changes the order. When the drawing order matters, give each object a `gltfx_draw_layer` (`glintfx/draw2d/draw_layer.hpp`): a lower layer is painted first, and pieces on the same layer keep the order in which you drew them.
- The click carries its own position, `event.mouse_pixel_position`, in the same pixels as the drawing.

## Pointing at an object that can go away

Sometimes one object has to follow another: an enemy chasing the player, a camera that tracks one unit, a health bar drawn over one enemy. In the example above, neither a pointer to a ball nor its index in the array is safe to keep from one step to the next. When a ball is removed, the last ball moves into its place, so a pointer or an index can then name another ball, or a place that no ball uses any more, with no warning.

Two changes let an object keep such a reference. First, objects stop moving: each one stays in its own slot until it is removed, so the slot number names it for its whole life. Second, each slot numbers the objects that pass through it, one after another, and that number is the generation. An id carries both numbers, the slot and the generation. Removing an object moves its slot on to the next generation, so the next object in that slot has a different generation, and an id kept from before finds nothing instead of the newcomer. So the generation catches the use of an id after its object was removed. It has a limit, set by the size of its counter, which the end of this section explains. Entity-component systems name their entities in the same way.

The pool below has a fixed number of slots, made together with it, as in the previous example, so it asks for no memory while the game runs. Save it as `object_pool.hpp`:

```cpp
// object_pool.hpp: objects in slots that never move, found through ids with a generation.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

// Names one object of an object_pool: the slot it lives in, and its generation in that slot.
// Generations start at one, so object_id{} never names an object.
struct object_id {
    std::uint32_t slot = 0;
    std::uint32_t generation = 0;

    bool operator==(const object_id &) const = default;
};

// A fixed number of slots, made together with the pool: it asks for no memory afterwards.
// An object stays in its slot until it is removed. From then on its id finds nothing, even
// after a newer object takes the same slot, within the limit that remove() explains.
template <class T, std::size_t capacity> class object_pool {
  public:
    object_pool() noexcept {
        // Every slot starts free. The free slots are kept as a stack, with slot 0 on top.
        for (std::size_t i = 0; i < capacity; ++i) {
            free_slots_[i] = static_cast<std::uint32_t>(capacity - 1 - i);
        }
    }

    // Adds a copy of the object and returns its id, or nothing when every slot is taken.
    std::optional<object_id> add(const T &object) noexcept {
        if (free_count_ == 0) {
            return std::nullopt;
        }
        --free_count_;
        const std::uint32_t slot = free_slots_[free_count_];
        entry &e = entries_[slot];
        e.object = object;
        e.alive = true;
        return object_id{slot, e.generation};
    }

    // Returns the object, or nullptr when it was removed. See remove() for the limit.
    T *find(object_id id) noexcept {
        entry *e = live_entry(id);
        return e != nullptr ? &e->object : nullptr;
    }

    // Removes the object, if it is still there. The slot moves on to the next generation, so
    // the object's id finds nothing, even after a newer object takes the slot. The limit: the
    // counter has 32 bits, so after about four billion removals in this one slot it comes back
    // to the same number, and an id that old would match again.
    void remove(object_id id) noexcept {
        entry *e = live_entry(id);
        if (e == nullptr) {
            return;
        }
        e->alive = false;
        ++e->generation;
        if (e->generation == 0) { // the counter went past its largest value
            e->generation = 1;    // zero stays free for object_id{}
        }
        free_slots_[free_count_] = id.slot;
        ++free_count_;
    }

    // Calls f(id, object) for each object, in slot order. Removing objects during the walk is
    // safe, since nothing moves; an object added during the walk may or may not be visited.
    template <class F> void for_each(F &&f) {
        for (std::uint32_t slot = 0; slot < capacity; ++slot) {
            entry &e = entries_[slot];
            if (e.alive) {
                f(object_id{slot, e.generation}, e.object);
            }
        }
    }

  private:
    struct entry {
        T object{};
        std::uint32_t generation = 1;
        bool alive = false;
    };

    entry *live_entry(object_id id) noexcept {
        if (id.slot >= capacity) {
            return nullptr;
        }
        entry &e = entries_[id.slot];
        return (e.alive && e.generation == id.generation) ? &e : nullptr;
    }

    std::array<entry, capacity> entries_{};
    std::array<std::uint32_t, capacity> free_slots_{};
    std::size_t free_count_ = capacity;
};
```

This short program shows the generation at work. It needs nothing from GlintFx, so it runs today:

```cpp
#include <cstdio>
#include <optional>
#include "object_pool.hpp"

struct coin {
    double x = 0.0;
};

int main() {
    object_pool<coin, 4> coins;
    const std::optional<object_id> first = coins.add({.x = 1.0});
    if (!first) {
        return 1;
    }
    coins.remove(*first);
    const std::optional<object_id> second = coins.add({.x = 2.0}); // takes the slot just freed
    if (!second) {
        return 1;
    }
    std::printf("first coin: slot %u, generation %u\n", first->slot, first->generation);
    std::printf("second coin: slot %u, generation %u\n", second->slot, second->generation);
    std::printf("the first id finds %s\n", coins.find(*first) != nullptr ? "a coin" : "nothing");
    if (const coin *found = coins.find(*second); found != nullptr) {
        std::printf("the second id finds the coin at x = %.1f\n", found->x);
    }
    return 0;
}
```

It prints:

```text
first coin: slot 0, generation 1
second coin: slot 0, generation 2
the first id finds nothing
the second id finds the coin at x = 2.0
```

In a game, the object that follows another one keeps the id, and looks the other object up again at each step. This seeker follows one ball of the previous example, once the balls live in an `object_pool<ball, 256>`:

```cpp
#include <algorithm>
#include <optional>

// Follows one ball by its id, and stops once find() returns nullptr for that id.
struct seeker {
    glintfx::gltfx_vec2_world center{320.0, 240.0};
    std::optional<object_id> target; // an id, never a pointer or an index: the ball can go away

    void update(object_pool<ball, 256> &balls, double seconds) noexcept {
        const ball *followed = target ? balls.find(*target) : nullptr;
        if (followed == nullptr) {
            target.reset(); // that ball is gone, even if a newer ball took its slot since
            return;
        }
        const double share = std::min(1.0, 2.0 * seconds); // part of the way at each step
        center.x += (followed->center.x - center.x) * share;
        center.y += (followed->center.y - center.y) * share;
    }
};
```

- To move the bouncing balls to the pool, put `object_pool<ball, 256> balls;` in place of the array and the count, add each ball with `balls.add()`, and go through the balls with `balls.for_each()`.
- The game gives the seeker its target with an id that `balls.add()` returned. The seeker follows that ball until it is gone, and then stops, even when a newer ball has taken the same slot in the meantime, within the limit below.
- Removing inside `for_each()` is safe, since nothing moves. Still remove at the end of the step, after every object has been updated, so that each object, whatever its place in the order of the update, sees the same set of objects during the step.
- A pointer from `find()` names that object only until it is removed, since the slot can then hold another object: keep the id from one step to the next, never the pointer.
- The limit is the size of the counter. A generation is a 32-bit number, so after about four billion removals in the same slot it comes back to the same number, and an id kept from that long ago would match the object then in that slot, if there is one. An id that is looked up at every step, and dropped as soon as `find()` returns `nullptr`, as the seeker does, could be fooled only if all those removals happened in its slot between one step and the next.
- Generations start at one, so `object_id{}` never names an object.
- An id names an object only in the pool that made it: given to another pool, it can find an object there that has nothing to do with it.

The same idea, as other projects explain it:

- [Handles are the better pointers](https://floooh.github.io/2018/06/17/handles-vs-pointers.html), by Andre Weissflog, the author of the sokol headers: why game code can hand out small handles to objects kept in arrays, instead of pointers, and how a generation counter in each slot, copied into the handle, catches the use of a handle after its object was destroyed.
- [slotmap](https://docs.rs/slotmap/), a Rust container whose keys carry a version, which catches the use of a key after its value was removed; its documentation also states the limit when the version wraps around.
- EnTT, an entity-component system for C++: its [documentation](https://github.com/skypjack/entt/wiki/Entity-Component-System) says that an entity identifier holds the entity and its version, and that the version goes up when the entity is destroyed, and [ECS back and forth, part 3](https://skypjack.github.io/2019-05-06-ecs-baf-part-3), on its author's blog, explains how an identifier kept with an older version is told apart.
- [Bevy, `Entity`](https://docs.rs/bevy/latest/bevy/prelude/struct.Entity.html): an index and a generation, and the generation goes up each time an entity with that index is despawned; the page also warns that an old `Entity` can still be mistaken for a newer one.

## A fixed step

`tick.elapsed` changes from one frame to the next. Physics and game rules often need a step of a fixed size instead, so that the same input gives the same result. `gltfx_fixed_step` (`glintfx/core/fixed_step.hpp`) adds up the elapsed time and tells you how many steps of `dt` to run now, and how far the time already is into the next step (`alpha`).

```cpp
#include <cstdint>
#include <glintfx/app/app_bind.hpp>
#include <glintfx/core/fixed_step.hpp>

// A box that falls and bounces on the floor, simulated in steps of a fixed size.
struct falling_box {
    double y = 40.0;          // its center, in pixels from the top
    double previous_y = 40.0; // where it was one step before
    double speed = 0.0;       // pixels per second, positive downwards

    void step(double seconds) noexcept {
        previous_y = y;
        speed += 1200.0 * seconds; // gravity
        y += speed * seconds;
        if (y > 440.0) { // the floor: bounce back with part of the speed
            y = 440.0;
            speed = -0.8 * speed;
        }
    }

    // Where to draw it: between the last two steps, by the part of a step not yet run.
    [[nodiscard]] double drawn_y(double alpha) const noexcept {
        return previous_y + (y - previous_y) * alpha;
    }
};

struct fixed_step_game {
    glintfx::gltfx_fixed_step physics{.dt = {.nanoseconds = 10'000'000}}; // 100 steps per second
    falling_box box;
    double alpha = 0.0; // written by on_frame, read by on_render

    void on_frame(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &tick) noexcept {
        const glintfx::gltfx_fixed_step_result due =
            glintfx::gltfx_fixed_step_accumulate(physics, tick.elapsed);
        const double step_seconds = glintfx::gltfx_duration_to_seconds(physics.dt);
        for (std::uint32_t i = 0; i < due.steps; ++i) {
            box.step(step_seconds);
        }
        alpha = due.alpha;
    }

    void on_render(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &) noexcept {
        glintfx::gltfx_renderer_2d &renderer = app.renderer();
        renderer.begin_frame({});
        renderer.fill_rect({{304.0, box.drawn_y(alpha) - 16.0}, {32.0, 32.0}},
                           {0.3F, 0.5F, 1.0F, 1.0F});
        if (const auto finished = renderer.finish_frame(); finished.has_error()) {
            app.fail(finished.err());
        }
    }
};

int main() {
    fixed_step_game game;
    const glintfx::gltfx_app_desc desc{.window = {.title = "Fixed step",
                                                  .application_id = "org.example.fixed_step",
                                                  .logical_size = {640, 480}}};
    const glintfx::gltfx_rslt<int> ran =
        glintfx::gltfx_run_app(desc, glintfx::gltfx_bind_app_callbacks(game));
    return ran.has_value() ? ran.value() : 1;
}
```

- `alpha` is kept in the game: `on_frame` writes it, and `on_render` only reads it. The box is drawn between its last two positions, so it moves smoothly at any screen rate.
- With `dt` at 10 milliseconds and `tick.elapsed` at most a quarter of a second, one frame runs at most 25 steps. When one step costs more time than `dt`, also set `max_steps`: the time beyond it is dropped, and the game falls behind once instead of never catching up.

## Images and other resources

A texture belongs to the renderer that made it, and it must be released before that renderer closes. GlintFx closes the renderer before `gltfx_run_app()` returns, while a game connected with `gltfx_bind_app_callbacks()` lives on. So release textures and atlases in `on_stop`; with a `std::optional`, that is one line.

`on_start` is the place to load them, and the place to decide what a missing file means. When it returns an error, no frame runs, `on_stop` still runs (to release what was already loaded), and `gltfx_run_app()` returns that same error, with the file's path.

```cpp
#include <cstdio>
#include <optional>
#include <string_view>
#include <utility>
#include <glintfx/app/app_bind.hpp>
#include <glintfx/image/png_decode.hpp>
#include <glintfx/platform/asset/png_file.hpp>

struct hero_game {
    // A texture must be gone before the renderer that made it closes. The optional lets on_stop
    // release it while the game object itself lives on.
    std::optional<glintfx::gltfx_texture_2d> hero;
    glintfx::gltfx_vec2_world corner{100.0, 100.0};

    glintfx::gltfx_rslt<void> on_start(glintfx::gltfx_app &app) noexcept {
        using started = glintfx::gltfx_rslt<void>;
        namespace image = glintfx::image;
        auto file = glintfx::asset::gltfx_png_load_file("assets/hero.png",
                                                        image::gltfx_png_output_format::rgba8);
        if (file.has_error()) {
            return started::err(file.err()); // or load another image and go on
        }
        const image::gltfx_png_owned_image &png = file.value();
        const auto view =
            image::gltfx_png_texture_view(png.decoded, {png.pixels.get(), png.pixels_bytes});
        if (view.has_error()) {
            return started::err(view.err());
        }
        auto texture = app.renderer().create_texture(view.value());
        if (texture.has_error()) {
            return started::err(texture.err());
        }
        hero.emplace(std::move(texture.value()));
        return started::ok();
    }

    void on_frame(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &tick) noexcept {
        corner.x += 30.0 * glintfx::gltfx_duration_to_seconds(tick.elapsed);
    }

    void on_render(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &) noexcept {
        glintfx::gltfx_renderer_2d &renderer = app.renderer();
        renderer.begin_frame({});
        if (hero.has_value()) {
            const double width = static_cast<double>(hero->width());
            const double height = static_cast<double>(hero->height());
            renderer.draw_texture(*hero, {.region = {.source = {{0.0, 0.0}, {width, height}}}},
                                  {corner, {width, height}});
        }
        if (const auto finished = renderer.finish_frame(); finished.has_error()) {
            app.fail(finished.err());
        }
    }

    // Runs also when on_start failed halfway: release whatever exists.
    void on_stop(glintfx::gltfx_app &) noexcept { hero.reset(); }
};

int main() {
    hero_game game;
    const glintfx::gltfx_app_desc desc{.window = {.title = "Hero",
                                                  .application_id = "org.example.hero",
                                                  .logical_size = {640, 480}}};
    const glintfx::gltfx_rslt<int> ran =
        glintfx::gltfx_run_app(desc, glintfx::gltfx_bind_app_callbacks(game));
    if (ran.has_error()) {
        // The error on_start returned, unchanged: its code and the file's path.
        const std::string_view code = glintfx::gltfx_err_code_name(ran.err().code());
        const std::string_view path = ran.err().path();
        std::fprintf(stderr, "could not run: %.*s %.*s\n", static_cast<int>(code.size()),
                     code.data(), static_cast<int>(path.size()), path.data());
        return 1;
    }
    return ran.value();
}
```

- `gltfx_png_load_file()` is experimental: its header is installed and usable, but its functions and types may change, or be removed, in a later release.
- Reading files does not need the app module: it works the same before `gltfx_run_app()` and after it returns. A program can read its settings first and fill `gltfx_app_desc` with them, since the description is an ordinary value.

## Handing the game over, and the ready-made main()

| | `gltfx_bind_app_callbacks(game)` | `gltfx_adopt_app_callbacks(new (std::nothrow) game{})` |
|---|---|---|
| Who owns the game | you | GlintFx |
| When it is destroyed | when your variable goes out of scope | once, after `on_stop` and before the renderer closes, on every way out, a refused call included |
| Textures inside it | released by you, in `on_stop` | released with the game, while the renderer is still open |
| After `gltfx_run_app()` returns | alive, as your methods left it | gone: do not touch it once it is handed over |

Both exist from `v0.15.0.0` on, and both also take the explicit form, with a `gltfx_app_methods` as their template argument. The `delete` that `gltfx_adopt_app_callbacks()` uses is compiled in your program, next to your `new`; GlintFx only decides when to call it. Use `new (std::nothrow)`: if memory runs out, `gltfx_run_app()` refuses the null pointer with an error, instead of an exception ending the program.

With the optional header `glintfx/app/main.hpp` (*from `v0.15.0.0` on*), GlintFx also writes the function the program starts in, `main()`. You write `gltfx_app_main()`, which receives the program's arguments and returns what to open and what to call.

- The arguments are a `gltfx_command_line` (*from `v0.15.0.0` on*): a list of `std::string_view` in UTF-8, without the program's name, so the first one is the first argument the user typed. Each one is followed by a zero, so `argument.data()` can go where a C function expects a string, such as the `%s` of `printf`. They stay valid for the whole run, so the window title can point into one of them.
- To end before anything opens, for `--help` or a wrong argument, return `.run = false` with an `.exit_code`. No window opens, no method of the game runs, no message box appears, and a game already handed over is destroyed.
- When the program cannot run, the reason goes to the standard error output. On Windows, the same text also goes to a message box when nobody would get to read that output: when the program has no console, or when its console closes with it, as when it was started with a double click. There is no box when the standard error output goes to a file or a pipe, with a console or without one, when the program runs in a terminal that stays open, or when `show_error_box` is `false`, and there is never one on Linux. One case is missed: when a wrapper such as `cmd /c` starts the program in a new console, that console is shared with the wrapper, so no box appears, even though the console closes when the program ends.
- On Windows, the header defines `WinMain()` as well as `main()`. Windows starts a window program in `WinMain()` and a console program in `main()`, and the linker uses the one that fits, so the same code builds as either kind of program, with no linker option to add.
- To write the entry point yourself, define `GLINTFX_MAIN_HANDLED` before the `#include`: the header then defines neither `main()` nor `WinMain()`. Your own `main()`, or your own `WinMain()` for a window program on Windows, returns `glintfx::gltfx_run_main(argc, argv, &gltfx_app_main)`, the same call that the header's `main()` makes. On Windows, `gltfx_run_main()` reads the arguments from the system and ignores `argc` and `argv`, so a `WinMain()` of your own can pass `0` and `nullptr`.
- Include the header in one file of the program only, since it defines the entry point.

```cpp
#include <cstdio>
#include <new>
#include <string_view>
#include <glintfx/app/main.hpp> // in ONE file of the program: it defines the entry point

struct clicker {
    int clicks = 0;

    void on_event(glintfx::gltfx_app &app, const glintfx::gltfx_input_event &event) noexcept {
        // After quit(), the rest of the step still runs, and its later clicks still arrive.
        if (clicks == 10 || event.kind != glintfx::gltfx_input_event_kind::mouse_button_pressed) {
            return;
        }
        ++clicks;
        if (clicks == 10) {
            app.quit(clicks); // the exit code of the program
        }
    }

    void on_frame(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}

    void on_render(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &) noexcept {
        const float shade = static_cast<float>(clicks) / 10.0F;
        app.renderer().begin_frame({.clear_color = glintfx::gltfx_rgba{shade, shade, shade, 1.0F}});
        if (const auto finished = app.renderer().finish_frame(); finished.has_error()) {
            app.fail(finished.err());
        }
    }
};

// The entry point that main.hpp defines calls this. The arguments arrive in UTF-8, without
// the program's name, so the window can be chosen at run time.
glintfx::gltfx_app_setup gltfx_app_main(glintfx::gltfx_command_line arguments) noexcept {
    bool small = false;
    for (const std::string_view argument : arguments) {
        if (argument == "--help") {
            std::puts("usage: clicker [--small]");
            return {.desc = {}, .callbacks = {}, .run = false, .exit_code = 0}; // nothing opens
        }
        if (argument != "--small") {
            // Each argument is followed by a zero, so data() can go to a C function.
            std::fprintf(stderr, "clicker: unknown argument %s\n", argument.data());
            return {.desc = {}, .callbacks = {}, .run = false, .exit_code = 2};
        }
        small = true;
    }
    return {.desc = {.window = {.title = "Ready-made main",
                                .application_id = "org.example.ready_made_main",
                                .logical_size = small ? glintfx::gltfx_window_size{320, 240}
                                                      : glintfx::gltfx_window_size{640, 480}}},
            // std::nothrow: when memory runs out, gltfx_run_app() refuses the null pointer and
            // the program reports it, instead of ending abruptly.
            .callbacks = glintfx::gltfx_adopt_app_callbacks(new (std::nothrow) clicker{})};
}
```

## As the game grows

- **Scenes.** A menu, the game itself and a pause screen are objects like any other. The game struct keeps which one is active, in an `enum` or a `std::variant`, and passes each method on to it. Changing the scene is a change of state: do it in `on_event` or `on_frame`, never in `on_render`.
- **Short references.** Pass the renderer to each `draw()`, as the examples do. Never keep the `gltfx_app` in an object: it is valid only while your method runs, and it cannot be copied or moved. A reference to the window, the context or the renderer, kept in an object, stays valid until `on_stop` returns; then the run closes them, and the reference dangles.
- **One run at a time.** A run opens one window and calls your methods on the thread that called `gltfx_run_app()`. While it is active, a second call is refused with an `invalid_argument` error whose `rejected_value()` is `"running"`, whether the call comes from inside one of your methods or from another thread (see [The order of a run](#the-order-of-a-run)). A call made after the previous run has returned is accepted.
- **Your own architecture.** If you prefer an entity-component system, a library such as EnTT or Flecs fits inside your game object: GlintFx only calls the methods.

## What exists today

| Names | Header | Status |
|---|---|---|
| `gltfx_run_app()`, `gltfx_app`, `gltfx_app_desc`, `gltfx_app_callbacks` | `glintfx/app/app.hpp` | exists, from `v0.15.0.0` on |
| `gltfx_bind_app_callbacks()`, `gltfx_adopt_app_callbacks()`, `gltfx_app_methods` | `glintfx/app/app_bind.hpp` | exists, from `v0.15.0.0` on |
| `gltfx_command_line` | `glintfx/app/command_line.hpp`, which `main.hpp` includes | exists, from `v0.15.0.0` on |
| `gltfx_app_main()`, `GLINTFX_MAIN_HANDLED` | `glintfx/app/main.hpp` | exists, from `v0.15.0.0` on |
| `gltfx_app_setup`, `gltfx_run_main()` | `glintfx/app/run_main.hpp`, which `main.hpp` includes | exists, from `v0.15.0.0` on |
| `gltfx_frame_tick`, `k_gltfx_max_frame_elapsed` | `glintfx/platform/loop/loop.hpp` | exists |
| `gltfx_fixed_step`, `gltfx_fixed_step_accumulate()` | `glintfx/core/fixed_step.hpp` | exists |
| `gltfx_duration`, `gltfx_duration_to_seconds()` | `glintfx/core/time.hpp` | exists |
| `gltfx_input_event`, `gltfx_input` | `glintfx/platform/input/input_event.hpp`, `glintfx/platform/input/input.hpp` | exists |
| `gltfx_renderer_2d`, `gltfx_texture_2d`, `gltfx_draw_layer` | `glintfx/draw2d/` | exists |
| `gltfx_png_texture_view()` | `glintfx/image/png_decode.hpp` | exists |
| `gltfx_png_load_file()` | `glintfx/platform/asset/png_file.hpp` | exists, experimental |

Without the app module, the frame loop (`glintfx/platform/loop/loop.hpp`, see [API reference: Main Loop](API-Main-Loop)) calls the same kind of methods; with the loop, you open the window, the context and the renderer yourself. Nothing paints a background there: give `begin_frame()` a `clear_color`, as `begin_frame({})` does, because with `std::nullopt` the frame shows whatever the driver left in the image.
