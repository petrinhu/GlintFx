# Organizing game objects

> **Status: a draft written before the code.** This page describes the app module, `glintfx/app/`, which is not in any released version of GlintFx yet. Each name the module adds is marked where it first appears, as *to come in APP-RUN 2*, *to come in APP-RUN 3* or *to come in APP-MAIN 2*: these are the steps of work in which each part arrives. Until then, the names and signatures on this page follow the approved plan and can still change in review. The examples compile against the planned headers, and none of them has run yet. Everything else the page uses (time, the fixed step, input, drawing, textures and PNG files) exists today. The table at the end lists both.

## The idea

GlintFx will open the window, the graphics context and the 2D renderer, run the frames, and close everything at the end. Your game is an object of your own, a struct or a class, with a few methods that GlintFx calls at known moments. GlintFx has no list of your objects, and it asks for no base class, no registration and no entity-component system: the objects are plain C++, organized the way your game needs.

The call that runs everything is `gltfx_run_app(desc, callbacks)` (*to come in APP-RUN 2*). `desc`, a `gltfx_app_desc`, says what to open; only the window needs filling in. `callbacks` says which of your methods to call. The call returns a `gltfx_rslt<int>`, the result type of every call that can fail in GlintFx (see [API reference: Core](wiki/API-Core.md#error-handling)): the code your game gave to `quit()`, or the error that stopped the run.

## What GlintFx calls, and when

| Method | Required | When GlintFx calls it | What belongs there |
|---|---|---|---|
| `on_start(app)`, which returns `gltfx_rslt<void>` | no | once, after the window, the context and the renderer are open | loading images and levels, reserving memory; return an error to stop before the first frame |
| `on_event(app, event)` | no | once for each input event of the step, in the order received, before `on_frame` | what must not be missed: a key press, a click and its position, a request to quit |
| `on_frame(app, tick)` | yes | once per step | every change to the game: movement, rules, collisions, objects that come and go |
| `on_render(app, tick)` | yes | after `on_frame`, only when there is an image to show | drawing the game as it is; never changing it, because this call can be skipped |
| `on_stop(app)` | no | once at the end, whenever `on_start` was reached, even if it failed | releasing what the renderer made: textures and atlases |

`app` is a `gltfx_app` (*to come in APP-RUN 2*). It gives you `window()`, `context()` and `renderer()`, and it ends the run with `quit(code)` or `fail(error)`. It is valid only while your method runs: use it, and what it returns, inside the call, and never keep it in an object.

All five methods are `noexcept`. An exception that leaves one of them ends the program (`std::terminate`), so a method that can fail returns its error or passes it to `app.fail()`.

`gltfx_bind_app_callbacks(game)` (*to come in APP-RUN 3*) connects the methods your struct has; `on_start`, `on_event` and `on_stop` are optional. A method with one of these names and the wrong form, or without `noexcept`, will not compile.

## The order of a run

Once the app module is in, a run will go like this:

1. GlintFx opens the display, the window, the graphics context, the renderer and the frame loop. If one of them fails, none of your methods runs, what was opened is closed, and `gltfx_run_app()` returns that error.
2. It calls `on_start`.
3. Then, at each step: `on_event` for each event of the step, `on_frame`, and `on_render` when there is an image to show. After `on_render`, GlintFx shows the image: you never present it yourself.
4. The run ends at the first of these: a method calls `app.quit(code)` or `app.fail(error)`, `on_start` returns an error, or the user closes the window. After `quit()` or `fail()`, no other method of the same step runs, and an image already drawn is still shown. A closed window ends the run after the whole step that received the request.
5. It calls `on_stop`, and then closes everything in the reverse order.

`gltfx_run_app()` returns the code given to `quit()`, 0 when the user closed the window, or the error that stopped the run. Everything runs on the thread that called it, with one window per call.

## A first game: one object

A game object is a struct with its state, a method that changes the state and a method that draws it. The game is a struct too: it owns its objects and passes on to them what GlintFx asks.

```cpp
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
            app.quit(); // on_stop runs, and gltfx_run_app() returns 0
        }
    }

    void on_frame(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &tick) noexcept {
        player.update(app.window().input(), glintfx::gltfx_duration_to_seconds(tick.elapsed));
    }

    void on_render(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &) noexcept {
        glintfx::gltfx_renderer_2d &renderer = app.renderer();
        renderer.begin_frame({.clear_color = glintfx::gltfx_rgba{0.1F, 0.1F, 0.15F, 1.0F}});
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
                                                  .logical_size = {640, 480}}};
    const glintfx::gltfx_rslt<int> ran =
        glintfx::gltfx_run_app(desc, glintfx::gltfx_bind_app_callbacks(game));
    return ran.has_value() ? ran.value() : 1;
}
```

- Positions are in pixels of the window's image, whose size `app.window().pixel_size()` gives. With no transform, that is the unit the renderer draws in.
- Movement is multiplied by the real time since the previous step, `tick.elapsed`, so the speed is the same at any frame rate. That time is never more than a quarter of a second (`k_gltfx_max_frame_elapsed`), so a long pause, such as a stop in the debugger, does not make objects jump across the screen.
- There are two ways to read input, and the example uses both. An event in `on_event` is for what must not be lost, like the Escape key. The state of the keys, read in `on_frame` through `app.window().input()`, is for what lasts, like a held arrow key. `key_is_down()` answers for the end of the step; adding `key_presses_this_step()` also counts a tap shorter than one step.
- `gltfx_bind_app_callbacks(game)` leaves the game yours. It is a local variable of `main()`, and it is still alive after `gltfx_run_app()` returns, as your methods left it.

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
        balls[count] = ball{.center = {event.mouse_pixel_position.x, event.mouse_pixel_position.y},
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

## A fixed step

`tick.elapsed` changes from one frame to the next. Physics and game rules often need a step of a fixed size instead, so that the same input gives the same result. `gltfx_fixed_step` (`glintfx/core/fixed_step.hpp`) adds up the elapsed time and tells you how many steps of `dt` to run now, and how far the time already is into the next step (`alpha`).

```cpp
#include <cstdint>
#include <glintfx/app/app_bind.hpp>
#include <glintfx/core/fixed_step.hpp>

// A box that falls and bounces on the floor, simulated in steps of a fixed size.
struct falling_box {
    double y = 40.0;          // its centre, in pixels from the top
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

A texture belongs to the renderer that made it, and it must be released before that renderer closes. GlintFx will close the renderer before `gltfx_run_app()` returns, while a game connected with `gltfx_bind_app_callbacks()` lives on. So release textures and atlases in `on_stop`; with a `std::optional`, that is one line.

`on_start` is the place to load them, and the place to decide what a missing file means. When it returns an error, no frame will run, `on_stop` will still run (to release what was already loaded), and `gltfx_run_app()` will return that same error, with the file's path.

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

Both are *to come in APP-RUN 3*. The `delete` that `gltfx_adopt_app_callbacks()` uses is compiled in your program, next to your `new`; GlintFx only decides when to call it. Use `new (std::nothrow)`: if memory runs out, `gltfx_run_app()` refuses the null pointer with an error, instead of an exception ending the program.

With the optional header `glintfx/app/main.hpp` (*to come in APP-MAIN 2*), GlintFx also writes `main()`. You write `gltfx_app_main()`, which receives the program's arguments in UTF-8, without the program's name, and returns what to open and what to call. When the program cannot run, the reason goes to the standard error output; on Windows, when the program has no console, it also goes to a message box, unless `show_error_box` is `false`. Include the header in one file of the program only, since it defines `main()`.

```cpp
#include <new>
#include <glintfx/app/main.hpp> // in ONE file of the program: it defines main()

struct clicker {
    int clicks = 0;

    void on_event(glintfx::gltfx_app &app, const glintfx::gltfx_input_event &event) noexcept {
        if (event.kind == glintfx::gltfx_input_event_kind::mouse_button_pressed) {
            ++clicks;
        }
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

// The main() that main.hpp defines calls this. The arguments arrive in UTF-8, without the
// program's name, so the window can be chosen at run time.
glintfx::gltfx_app_setup gltfx_app_main(glintfx::gltfx_command_line arguments) noexcept {
    const bool small = !arguments.empty() && arguments[0] == "--small";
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
- **Short references.** Pass the renderer to each `draw()`, as the examples do. A `gltfx_app`, a window or a renderer kept inside an object becomes a dangling reference once the call ends.
- **One window, one thread.** The first version of the app module will run one window per call of `gltfx_run_app()`, on the thread that called it. A call of `gltfx_run_app()` from inside one of your methods will be refused with `invalid_argument`.
- **Your own architecture.** If you prefer an entity-component system, a library such as EnTT or Flecs fits inside your game object: GlintFx only calls the methods.

## What exists today, and what is to come

| Names | Header | Status |
|---|---|---|
| `gltfx_run_app()`, `gltfx_app`, `gltfx_app_desc`, `gltfx_app_callbacks` | `glintfx/app/app.hpp` | to come in APP-RUN 2 |
| `gltfx_bind_app_callbacks()`, `gltfx_adopt_app_callbacks()` | `glintfx/app/app_bind.hpp` | to come in APP-RUN 3 |
| `gltfx_app_main()`, `gltfx_app_setup`, `gltfx_command_line`, `gltfx_run_main()` | `glintfx/app/main.hpp` | to come in APP-MAIN 2 |
| `gltfx_frame_tick`, `k_gltfx_max_frame_elapsed` | `glintfx/platform/loop/loop.hpp` | exists |
| `gltfx_fixed_step`, `gltfx_fixed_step_accumulate()` | `glintfx/core/fixed_step.hpp` | exists |
| `gltfx_duration`, `gltfx_duration_to_seconds()` | `glintfx/core/time.hpp` | exists |
| `gltfx_input_event`, `gltfx_input` | `glintfx/platform/input/input_event.hpp`, `glintfx/platform/input/input.hpp` | exists |
| `gltfx_renderer_2d`, `gltfx_texture_2d`, `gltfx_draw_layer` | `glintfx/draw2d/` | exists |
| `gltfx_png_texture_view()` | `glintfx/image/png_decode.hpp` | exists |
| `gltfx_png_load_file()` | `glintfx/platform/asset/png_file.hpp` | exists, experimental |

Until the app module arrives, the frame loop that exists today (`glintfx/platform/loop/loop.hpp`, see [API reference: Main Loop](wiki/API-Main-Loop.md)) calls the same kind of methods; with it, you open the window, the context and the renderer yourself.
