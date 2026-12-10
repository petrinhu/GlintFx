// SPDX-License-Identifier: AGPL-3.0-or-later
// wl_keyboard_test.cpp - WL-KEYBOARD (ordem-wl-entrada.md, section 3, promise I3, and
// section 4): the keyboard of the nested KWin, through the real wayland layer.
//
// One real window (a wayland_window_adapter with a shm buffer attached, so the compositor
// maps it), the real seat (wayland_seat_adapter), the real seat_input with its keyboard
// adapter and window_input, and the fake-input injector on a second connection. The
// public API delivers no input events yet (INPUT-EVENTS, W7), so the path is the internal
// one, the same shape seat_test.cpp uses.
//
// Case 1 (this file, first step): the A key goes down and comes up. Every wait is for an
// event; the 5 s budget only reports what did not arrive. Injected keys are released on
// every exit path.
//
// WHAT THIS FIXTURE DOES NOT PROVE, DECLARED: the rest of I3 and I5 to I7, and the mouse,
// are separate cases of this file and of wl_pointer_test.cpp.

#include <sys/mman.h>
#include <unistd.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <wayland-client.h>

#include "checked_stdio.hpp"
#include "fake_input_injector.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/input/input_step.hpp"
#include "platform/input/physical_key.hpp"
#include "platform/input/seat_capabilities.hpp"
#include "platform/wayland/display_adapter.hpp"
#include "platform/wayland/seat_adapter.hpp"
#include "platform/wayland/seat_input.hpp"
#include "platform/wayland/shell_adapter.hpp"
#include "platform/wayland/window_adapter.hpp"
#include "platform/wayland/window_input.hpp"
#include "platform/window/window_state.hpp"
#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

namespace {

constexpr std::uint32_t k_window_id = 1;
constexpr std::uint32_t k_window_width = 320;
constexpr std::uint32_t k_window_height = 240;
constexpr std::uint32_t k_shm_version = 1;
constexpr std::uint32_t k_evdev_key_a = 30;      // KEY_A in linux/input-event-codes.h
constexpr std::uint32_t k_evdev_key_s = 31;      // KEY_S
constexpr std::uint32_t k_evdev_key_lshift = 42; // KEY_LEFTSHIFT
constexpr std::uint32_t k_evdev_key_rshift = 54; // KEY_RIGHTSHIFT
constexpr std::uint32_t k_window_id_2 = 2;
constexpr int k_wait_seconds = 5;
constexpr int k_wait_slice_ms = 20;

// Facts the seat delivered, plus the window input that turns them into the step the game reads.
struct keyboard_harness {
    glintfx::platform::wayland_window_input *window = nullptr;
    std::array<glintfx::input_fact, 64> facts{};
    std::size_t count = 0;
};

void record_fact(keyboard_harness &self, const glintfx::input_fact &fact) noexcept {
    if (self.count < self.facts.size()) {
        self.facts[self.count] = fact;
        ++self.count;
    }
}

// Called from libwayland's C dispatch: noexcept, nothing here throws (GL-22).
void deliver(void *context, std::uint32_t window, const glintfx::input_fact &fact) noexcept {
    auto *self = static_cast<keyboard_harness *>(context);
    if (window != k_window_id || self->window == nullptr) {
        return;
    }
    self->window->apply(fact);
    record_fact(*self, fact);
}

void repeat_changed(void *context, std::uint32_t rate_per_s,
                    glintfx::gltfx_duration delay) noexcept {
    auto *self = static_cast<keyboard_harness *>(context);
    if (self->window != nullptr) {
        self->window->configure_repeat(rate_per_s, delay);
    }
}

bool saw(const keyboard_harness &self, glintfx::input_fact_kind kind,
         glintfx::gltfx_physical_key key) noexcept {
    for (std::size_t i = 0; i < self.count; ++i) {
        if (self.facts[i].kind == kind && self.facts[i].key == key) {
            return true;
        }
    }
    return false;
}

// Pumps until `done` holds, or reports false after the budget. Every wait is for an event.
template <typename Done>
bool pump_until(glintfx::platform::wayland_display_adapter &display, Done done) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(k_wait_seconds);
    while (!done()) {
        if (display.pump_events().has_error()) {
            return false;
        }
        if (done()) {
            return true;
        }
        if (std::chrono::steady_clock::now() > deadline) {
            return false;
        }
        (void)display.wait_events(k_wait_slice_ms);
    }
    return true;
}

// Attaches a blank ARGB buffer, so the compositor maps the surface and can focus it.
bool map_window(glintfx::platform::wayland_display_adapter &display, wl_surface *surface) {
    const glintfx::platform::wayland_global *global = display.globals().find_by_interface("wl_shm");
    if (global == nullptr) {
        return false;
    }
    glintfx::gltfx_rslt<void *> bound = display.bind(*global, wl_shm_interface, k_shm_version);
    if (bound.has_error()) {
        return false;
    }
    auto *shm = static_cast<wl_shm *>(bound.value());
    const std::size_t bytes = std::size_t{k_window_width} * k_window_height * 4;
    const int fd = memfd_create("wl_keyboard_test", 0);
    if (fd < 0 || ftruncate(fd, static_cast<off_t>(bytes)) != 0) {
        return false;
    }
    wl_shm_pool *pool = wl_shm_create_pool(shm, fd, static_cast<std::int32_t>(bytes));
    ::close(fd);
    wl_proxy_destroy(reinterpret_cast<wl_proxy *>(shm));
    if (pool == nullptr) {
        return false;
    }
    wl_buffer *buffer = wl_shm_pool_create_buffer(
        pool, 0, static_cast<std::int32_t>(k_window_width),
        static_cast<std::int32_t>(k_window_height), static_cast<std::int32_t>(k_window_width * 4),
        WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    if (buffer == nullptr) {
        return false;
    }
    wl_surface_attach(surface, buffer, 0, 0);
    wl_surface_damage(surface, 0, 0, static_cast<std::int32_t>(k_window_width),
                      static_cast<std::int32_t>(k_window_height));
    wl_surface_commit(surface);
    return true;
}

void fail(const char *what) {
    glintfx::container_fixture::checked_fprintf(stderr, "wl_keyboard_test: FAIL - %s\n", what);
}

// The seat's capability changes reach seat_input through the seat's route. Production does not
// wire this yet; this fixture wires it itself, so an injector that adds a device is seen.
void route_seat_change(void *context,
                       const glintfx::platform::seat_capabilities &capabilities) noexcept {
    static_cast<glintfx::platform::seat_input *>(context)->capabilities_changed(capabilities);
}

// Closes the step of one edge, then checks what that step alone says about A: one press and
// nothing else with the key down, or one release and nothing else with the key up.
bool check_key_edge(glintfx::platform::wayland_window_input &input, glintfx::gltfx_physical_key key,
                    bool pressed);

bool check_edge(glintfx::platform::wayland_window_input &input, bool pressed) {
    return check_key_edge(input, glintfx::gltfx_physical_key::letter_a, pressed);
}

// Checks one key's edge on its own step: one press (down) or one release (up), nothing else.
bool check_key_edge(glintfx::platform::wayland_window_input &input, glintfx::gltfx_physical_key key,
                    bool pressed) {
    input.close_step(glintfx::gltfx_now());
    const glintfx::input_step &step = input.step();
    const std::uint32_t want_presses = pressed ? 1U : 0U;
    const std::uint32_t want_releases = pressed ? 0U : 1U;
    const bool down = step.key_is_down(key);
    const bool ok = step.key_presses(key) == want_presses &&
                    step.key_releases(key) == want_releases && down == pressed;
    if (!ok) {
        glintfx::container_fixture::checked_fprintf(
            stderr,
            "wl_keyboard_test: FAIL - passo da borda %s da tecla %u: presses=%u releases=%u "
            "down=%d (esperado %u, %u, %d)\n",
            pressed ? "de descida" : "de subida", static_cast<unsigned>(key), step.key_presses(key),
            step.key_releases(key), down ? 1 : 0, want_presses, want_releases, pressed ? 1 : 0);
    }
    return ok;
}

// One key down, then up: each edge is waited for by its own fact and checked on its own step.
bool tap_key(glintfx::platform::wayland_display_adapter &display,
             glintfx::container::fake_input_injector &injector, keyboard_harness &harness,
             glintfx::platform::wayland_window_input &input, std::uint32_t code,
             glintfx::gltfx_physical_key key) {
    harness.count = 0;
    injector.key(code, true);
    if (!pump_until(display,
                    [&] { return saw(harness, glintfx::input_fact_kind::key_pressed, key); })) {
        fail("uma tecla apertada nao chegou como key_pressed");
        return false;
    }
    if (!check_key_edge(input, key, true)) {
        return false;
    }
    harness.count = 0;
    injector.key(code, false);
    if (!pump_until(display,
                    [&] { return saw(harness, glintfx::input_fact_kind::key_released, key); })) {
        fail("uma tecla solta nao chegou como key_released");
        return false;
    }
    return check_key_edge(input, key, false);
}

} // namespace

int main() {
    // The container facts come FIRST. Outside the test container nothing below opens (no
    // display, no window, no seat): a run on the live session refuses here and touches nothing.
    std::string refusal;
    if (!glintfx::container::test_container_facts_ok(refusal)) {
        glintfx::container_fixture::checked_fprintf(stderr, "wl_keyboard_test: %s\n",
                                                    refusal.c_str());
        return EXIT_FAILURE;
    }
    glintfx::container_fixture::checked_setvbuf(stdout, nullptr, _IONBF, 0);
    glintfx::platform::wayland_display_adapter display;
    if (display.open().has_error()) {
        fail("display.open()");
        return EXIT_FAILURE;
    }
    glintfx::platform::wayland_shell_adapter shell;
    if (shell.open(display).has_error()) {
        fail("shell.open()");
        return EXIT_FAILURE;
    }
    glintfx::platform::wayland_seat_adapter seat;
    if (seat.open(display).has_error()) {
        fail("seat.open()");
        return EXIT_FAILURE;
    }
    glintfx::platform::window_state state;
    state.apply_logical_size(k_window_width, k_window_height);
    glintfx::platform::wayland_window_input window_input(state);
    keyboard_harness harness;
    harness.window = &window_input;
    glintfx::platform::seat_input seats(glintfx::platform::input_fact_sink{
        .context = &harness, .deliver = &deliver, .repeat_changed = &repeat_changed});
    seats.attach(seat.native_seat());
    seats.open_cursor(display, shell.compositor());
    // The capability events reach seat_input through the seat's route, the same path INPUT-EVENTS
    // will use (ordem atom 5, display_backend::open). Set before the window opens, so the events
    // that its roundtrips deliver are routed, not replayed by hand.
    seat.set_change_route(glintfx::platform::seat_change_route{&seats, &route_seat_change});
    glintfx::platform::wayland_window_adapter window;
    const glintfx::platform::wayland_window_desc desc{
        .logical_width = k_window_width,
        .logical_height = k_window_height,
        .title = "wl_keyboard_test",
        .application_id = "org.glintfx.wl_keyboard_test",
    };
    if (window.open(display, shell, desc).has_error()) {
        fail("window.open()");
        return EXIT_FAILURE;
    }
    if (!map_window(display, window.surface())) {
        fail("map_window(): wl_shm buffer or attach failed");
        return EXIT_FAILURE;
    }
    if (!seats.add_window(window.surface(), k_window_id)) {
        fail("seat_input.add_window() refused the window");
        return EXIT_FAILURE;
    }
    int exit_code = EXIT_SUCCESS;
    if (!pump_until(display, [&] {
            return saw(harness, glintfx::input_fact_kind::focus_gained,
                       glintfx::gltfx_physical_key::unknown);
        })) {
        fail("sem focus_gained: o compositor nao deu foco de teclado a janela (ou o teclado nao "
             "existe)");
        exit_code = EXIT_FAILURE;
    }
    glintfx::container::fake_input_injector injector;
    if (exit_code == EXIT_SUCCESS && !injector.connect()) {
        glintfx::container_fixture::checked_fprintf(stderr, "wl_keyboard_test: %s\n",
                                                    std::string(injector.refusal()).c_str());
        exit_code = EXIT_FAILURE;
    }
    const glintfx::gltfx_physical_key key_a = glintfx::gltfx_physical_key::letter_a;
    bool held = false; // true only while A is down in the compositor, by our own press
    if (exit_code == EXIT_SUCCESS) {
        held = true;
        injector.key(k_evdev_key_a, true);
        if (!pump_until(display, [&] {
                return saw(harness, glintfx::input_fact_kind::key_pressed, key_a);
            })) {
            fail("A baixou e nenhum key_pressed(letter_a) chegou");
            exit_code = EXIT_FAILURE;
        } else if (!check_edge(window_input, true)) {
            exit_code = EXIT_FAILURE;
        }
    }
    if (exit_code == EXIT_SUCCESS) {
        held = false;
        injector.key(k_evdev_key_a, false);
        if (!pump_until(display, [&] {
                return saw(harness, glintfx::input_fact_kind::key_released, key_a);
            })) {
            fail("A subiu e nenhum key_released(letter_a) chegou");
            exit_code = EXIT_FAILURE;
        } else if (!check_edge(window_input, false)) {
            exit_code = EXIT_FAILURE;
        }
    }
    // Two keys down at the same time: each one gets its own press, and both stay down until
    // released.
    bool held_s = false;
    if (exit_code == EXIT_SUCCESS) {
        harness.count = 0;
        held = true;
        held_s = true;
        injector.key(k_evdev_key_a, true);
        injector.key(k_evdev_key_s, true);
        const glintfx::gltfx_physical_key key_s = glintfx::gltfx_physical_key::letter_s;
        if (!pump_until(display, [&] {
                return saw(harness, glintfx::input_fact_kind::key_pressed, key_a) &&
                       saw(harness, glintfx::input_fact_kind::key_pressed, key_s);
            })) {
            fail("duas teclas apertadas: nao chegaram os dois key_pressed");
            exit_code = EXIT_FAILURE;
        } else {
            window_input.close_step(glintfx::gltfx_now());
            const glintfx::input_step &step = window_input.step();
            if (step.key_presses(key_a) != 1 || step.key_presses(key_s) != 1 ||
                !step.key_is_down(key_a) || !step.key_is_down(key_s)) {
                fail("duas teclas: passo sem um press cada e as duas abaixadas");
                exit_code = EXIT_FAILURE;
            }
        }
        harness.count = 0;
        held = false;
        held_s = false;
        injector.key(k_evdev_key_a, false);
        injector.key(k_evdev_key_s, false);
        if (exit_code == EXIT_SUCCESS && !pump_until(display, [&] {
                return saw(harness, glintfx::input_fact_kind::key_released, key_a) &&
                       saw(harness, glintfx::input_fact_kind::key_released, key_s);
            })) {
            fail("duas teclas soltas: nao chegaram os dois key_released");
            exit_code = EXIT_FAILURE;
        }
        if (exit_code == EXIT_SUCCESS) {
            window_input.close_step(glintfx::gltfx_now());
            const glintfx::input_step &step = window_input.step();
            if (step.key_releases(key_a) != 1 || step.key_releases(key_s) != 1 ||
                step.key_is_down(key_a) || step.key_is_down(key_s)) {
                fail("duas teclas soltas: passo sem um release cada e nenhuma abaixada");
                exit_code = EXIT_FAILURE;
            }
        }
    }
    // Shift left and Shift right are two physical keys with their own names.
    if (exit_code == EXIT_SUCCESS &&
        !tap_key(display, injector, harness, window_input, k_evdev_key_lshift,
                 glintfx::gltfx_physical_key::left_shift)) {
        exit_code = EXIT_FAILURE;
    }
    if (exit_code == EXIT_SUCCESS &&
        !tap_key(display, injector, harness, window_input, k_evdev_key_rshift,
                 glintfx::gltfx_physical_key::right_shift)) {
        exit_code = EXIT_FAILURE;
    }
    // Focus taken by another window while A is held (I5): the held key is cancelled on the step,
    // and the focus loss is delivered; the key up that follows goes to the other window.
    if (exit_code == EXIT_SUCCESS) {
        harness.count = 0;
        held = true;
        injector.key(k_evdev_key_a, true);
        if (!pump_until(display, [&] {
                return saw(harness, glintfx::input_fact_kind::key_pressed, key_a);
            })) {
            fail("foco: A baixou e nenhum key_pressed(letter_a) chegou");
            exit_code = EXIT_FAILURE;
        } else if (!check_edge(window_input, true)) {
            exit_code = EXIT_FAILURE;
        }
    }
    if (exit_code == EXIT_SUCCESS) {
        harness.count = 0;
        glintfx::platform::wayland_window_adapter other;
        const glintfx::platform::wayland_window_desc other_desc{
            .logical_width = k_window_width,
            .logical_height = k_window_height,
            .title = "wl_keyboard_test (outra janela)",
            .application_id = "org.glintfx.wl_keyboard_test",
        };
        if (other.open(display, shell, other_desc).has_error() ||
            !map_window(display, other.surface()) ||
            !seats.add_window(other.surface(), k_window_id_2)) {
            fail("foco: a outra janela nao abriu, nao mapeou ou nao entrou no seat");
            exit_code = EXIT_FAILURE;
        } else {
            if (!pump_until(display, [&] {
                    return saw(harness, glintfx::input_fact_kind::focus_lost,
                               glintfx::gltfx_physical_key::unknown);
                })) {
                fail("foco: a janela nao perdeu o foco para a outra janela");
                exit_code = EXIT_FAILURE;
            } else if (!check_key_edge(window_input, key_a, false)) {
                exit_code = EXIT_FAILURE;
            }
            held = false;
            injector.key(k_evdev_key_a, false);
        }
        other.close();
    }
    // Released on every path, but only if our own press is still held: no second release on the
    // good path.
    if (held) {
        injector.key(k_evdev_key_a, false);
    }
    if (held_s) {
        injector.key(k_evdev_key_s, false);
    }
    injector.disconnect();
    seat.set_change_route(glintfx::platform::seat_change_route{});
    seats.close();
    seat.close();
    window.close();
    shell.close();
    display.close();
    if (exit_code == EXIT_SUCCESS) {
        glintfx::container_fixture::checked_fprintf(
            stdout,
            "wl_keyboard_test: OK - A desceu (1 descida, abaixada) e subiu (1 subida, solta), "
            "conferido por borda\n");
    }
    return exit_code;
}
