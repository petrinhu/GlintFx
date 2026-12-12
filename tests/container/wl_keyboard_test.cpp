// SPDX-License-Identifier: AGPL-3.0-or-later
// wl_keyboard_test.cpp - WL-KEYBOARD (ordem-wl-entrada.md, section 3, promises I3, I5, I6, I7,
// and the Shift keys of I3): the keyboard of the nested KWin, through the real wayland layer.
//
// One real window (a wayland_window_adapter with a shm buffer attached, so the compositor
// maps it), the real seat (wayland_seat_adapter), the real seat_input with its keyboard
// adapter and window_input, and the fake-input injector on a second connection. The
// public API delivers no input events yet (INPUT-EVENTS, W7), so the path is the internal
// one, the same shape seat_test.cpp uses.
//
// The cases run in order and the first failure stops the run with exit 1. Each case prints
// one "OK <case>" line when it passes, and the last line counts them. Every wait is for an
// event; the 5 s budget only reports what did not arrive. An injected key is released on every
// exit path by key_down_guard, unless the case releases it itself and disarms the guard.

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
#include <glintfx/platform/input/physical_key.hpp>

namespace {

constexpr std::uint32_t k_window_id = 1;
constexpr std::uint32_t k_window_id_2 = 2;
constexpr std::uint32_t k_window_width = 320;
constexpr std::uint32_t k_window_height = 240;
constexpr std::uint32_t k_shm_version = 1;
constexpr std::uint32_t k_evdev_key_a = 30;      // KEY_A in linux/input-event-codes.h
constexpr std::uint32_t k_evdev_key_s = 31;      // KEY_S
constexpr std::uint32_t k_evdev_key_lshift = 42; // KEY_LEFTSHIFT
constexpr std::uint32_t k_evdev_key_rshift = 54; // KEY_RIGHTSHIFT
constexpr int k_wait_seconds = 5;
constexpr int k_wait_slice_ms = 20;
constexpr int k_settle_ms = 300;

using glintfx::gltfx_physical_key;
using glintfx::input_fact_kind;
using glintfx::platform::wayland_display_adapter;
using glintfx::platform::wayland_window_adapter;
using glintfx::platform::wayland_window_desc;
using glintfx::platform::wayland_window_input;

// Facts the seat delivered, plus the window input that turns them into the step the game reads.
struct keyboard_harness {
    wayland_window_input *window = nullptr;
    std::array<glintfx::input_fact, 64> facts{};
    std::size_t count = 0;
};

// Everything a case needs, owned by main.
struct fixture {
    wayland_display_adapter &display;
    glintfx::platform::wayland_shell_adapter &shell;
    glintfx::platform::wayland_seat_adapter &seat;
    glintfx::platform::seat_input &seats;
    wayland_window_input &input;
    keyboard_harness &harness;
    glintfx::container::fake_input_injector &injector;
};

void fail(const char *what) {
    glintfx::container_fixture::checked_fprintf(stderr, "wl_keyboard_test: FAIL - %s\n", what);
}

void ok(const char *what) {
    glintfx::container_fixture::checked_fprintf(stdout, "wl_keyboard_test: OK %s\n", what);
}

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
    const auto *self = static_cast<keyboard_harness *>(context);
    if (self->window != nullptr) {
        self->window->configure_repeat(rate_per_s, delay);
    }
}

// The seat's capability changes reach seat_input through the seat's route. Production does not
// wire this yet; this fixture wires it itself, so an injector that adds a device is seen.
void route_seat_change(void *context,
                       const glintfx::platform::seat_capabilities &capabilities) noexcept {
    static_cast<glintfx::platform::seat_input *>(context)->capabilities_changed(capabilities);
}

bool saw(const keyboard_harness &self, input_fact_kind kind, gltfx_physical_key key) noexcept {
    for (std::size_t i = 0; i < self.count; ++i) {
        if (self.facts[i].kind == kind && self.facts[i].key == key) {
            return true;
        }
    }
    return false;
}

// Pumps until `done` holds, or reports false after the budget. Every wait is for an event.
template <typename Done> bool pump_until(wayland_display_adapter &display, Done done) {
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

// Waits for `ms` of compositor events, so an event that must NOT arrive has had time to.
bool pump_for(wayland_display_adapter &display, int ms) {
    const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    while (std::chrono::steady_clock::now() < until) {
        if (display.pump_events().has_error()) {
            return false;
        }
        (void)display.wait_events(k_wait_slice_ms);
    }
    return true;
}

// Attaches a blank ARGB buffer, so the compositor maps the surface and can focus it.
bool map_window(wayland_display_adapter &display, wl_surface *surface) {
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

// Checks one key's edge on its own step: one press (down) or one release (up), nothing else.
bool check_key_edge(wayland_window_input &input, gltfx_physical_key key, bool pressed) {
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

// Releases an injected key when it leaves scope, unless the case released it and disarmed it.
class key_down_guard {
  public:
    key_down_guard(glintfx::container::fake_input_injector &injector, std::uint32_t code)
        : m_injector(injector), m_code(code) {}
    ~key_down_guard() {
        if (m_armed) {
            m_injector.key(m_code, false);
        }
    }
    key_down_guard(const key_down_guard &) = delete;
    key_down_guard &operator=(const key_down_guard &) = delete;
    void press() {
        m_injector.key(m_code, true);
        m_armed = true;
    }
    void release() {
        m_injector.key(m_code, false);
        m_armed = false;
    }
    void disarm() { m_armed = false; }

  private:
    glintfx::container::fake_input_injector &m_injector;
    std::uint32_t m_code;
    bool m_armed = false;
};

// Waits for one fact kind of one key, then closes the step of that edge and checks it.
bool wait_and_check(fixture &f, input_fact_kind kind, gltfx_physical_key key, bool pressed,
                    const char *what) {
    if (!pump_until(f.display, [&] { return saw(f.harness, kind, key); })) {
        fail(what);
        return false;
    }
    return check_key_edge(f.input, key, pressed);
}

// One key down, then up: each edge is waited for by its own fact and checked on its own step.
bool tap_key(fixture &f, std::uint32_t code, gltfx_physical_key key, const char *name) {
    f.harness.count = 0;
    key_down_guard guard(f.injector, code);
    guard.press();
    if (!wait_and_check(f, input_fact_kind::key_pressed, key, true, name)) {
        return false;
    }
    f.harness.count = 0;
    guard.release();
    return wait_and_check(f, input_fact_kind::key_released, key, false, name);
}

// I3, with A: one key goes down and comes up.
bool case_key_a(fixture &f) {
    return tap_key(f, k_evdev_key_a, gltfx_physical_key::letter_a,
                   "I3: A baixou e nenhum key_pressed(letter_a) chegou");
}

// I3: two keys down at the same time; each has its own press, and both stay down until released.
bool case_two_keys_at_once(fixture &f) {
    f.harness.count = 0;
    key_down_guard guard_a(f.injector, k_evdev_key_a);
    key_down_guard guard_s(f.injector, k_evdev_key_s);
    guard_a.press();
    guard_s.press();
    if (!pump_until(f.display, [&] {
            return saw(f.harness, input_fact_kind::key_pressed, gltfx_physical_key::letter_a) &&
                   saw(f.harness, input_fact_kind::key_pressed, gltfx_physical_key::letter_s);
        })) {
        fail("I3 duas teclas: nao chegaram os dois key_pressed");
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    const glintfx::input_step &down = f.input.step();
    if (down.key_presses(gltfx_physical_key::letter_a) != 1 ||
        down.key_presses(gltfx_physical_key::letter_s) != 1 ||
        !down.key_is_down(gltfx_physical_key::letter_a) ||
        !down.key_is_down(gltfx_physical_key::letter_s)) {
        fail("I3 duas teclas: o passo nao tem um press de cada e as duas abaixadas");
        return false;
    }
    f.harness.count = 0;
    guard_a.release();
    guard_s.release();
    if (!pump_until(f.display, [&] {
            return saw(f.harness, input_fact_kind::key_released, gltfx_physical_key::letter_a) &&
                   saw(f.harness, input_fact_kind::key_released, gltfx_physical_key::letter_s);
        })) {
        fail("I3 duas teclas: nao chegaram os dois key_released");
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    const glintfx::input_step &up = f.input.step();
    return up.key_releases(gltfx_physical_key::letter_a) == 1 &&
           up.key_releases(gltfx_physical_key::letter_s) == 1 &&
           !up.key_is_down(gltfx_physical_key::letter_a) &&
           !up.key_is_down(gltfx_physical_key::letter_s);
}

// I3: Shift left and Shift right are two physical keys with their own names.
bool case_shift_left_and_right(fixture &f) {
    return tap_key(f, k_evdev_key_lshift, gltfx_physical_key::left_shift,
                   "I3 Shift esquerdo: nao chegou como key_pressed(left_shift)") &&
           tap_key(f, k_evdev_key_rshift, gltfx_physical_key::right_shift,
                   "I3 Shift direito: nao chegou como key_pressed(right_shift)");
}

// I7: a held key repeats on the window's own schedule, and no repeat ever counts as a press.
bool case_held_key_repeats(fixture &f) {
    const gltfx_physical_key key = gltfx_physical_key::letter_a;
    f.harness.count = 0;
    key_down_guard guard(f.injector, k_evdev_key_a);
    guard.press();
    if (!wait_and_check(f, input_fact_kind::key_pressed, key, true,
                        "I7: a tecla nao chegou como key_pressed")) {
        return false;
    }
    std::uint32_t repeats = 0;
    std::uint32_t presses_while_held = 0;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(k_wait_seconds);
    while (repeats == 0 && std::chrono::steady_clock::now() < deadline) {
        if (f.display.pump_events().has_error()) {
            break;
        }
        (void)f.display.wait_events(k_wait_slice_ms);
        f.input.close_step(glintfx::gltfx_now());
        repeats += f.input.step().key_repeats(key);
        presses_while_held += f.input.step().key_presses(key);
    }
    f.harness.count = 0;
    guard.release();
    if (repeats == 0) {
        fail("I7: a tecla segurada nao repetiu dentro do prazo");
        return false;
    }
    if (presses_while_held != 0) {
        fail("I7: uma repeticao contou como press");
        return false;
    }
    return wait_and_check(f, input_fact_kind::key_released, key, false,
                          "I7: a tecla solta nao chegou como key_released");
}

// Opens another window on the same seat, maps it, and gives it the focus.
bool open_other_window(fixture &f, wayland_window_adapter &other, const char *title) {
    const wayland_window_desc desc{
        .logical_width = k_window_width,
        .logical_height = k_window_height,
        .title = title,
        .application_id = "org.glintfx.wl_keyboard_test",
    };
    if (other.open(f.display, f.shell, desc).has_error() ||
        !map_window(f.display, other.surface()) ||
        !f.seats.add_window(other.surface(), k_window_id_2)) {
        fail("a outra janela nao abriu, nao mapeou ou nao entrou no seat");
        return false;
    }
    return true;
}

// Takes the seat's entry of the other window out before it is closed.
void close_other_window(fixture &f, wayland_window_adapter &other) {
    f.seats.remove_window(other.surface());
    other.close();
}

// I5: another window takes the focus while A is held. The step cancels A, on the focus loss.
bool case_focus_lost_cancels_held_key(fixture &f) {
    const gltfx_physical_key key = gltfx_physical_key::letter_a;
    f.harness.count = 0;
    key_down_guard guard(f.injector, k_evdev_key_a);
    guard.press();
    if (!wait_and_check(f, input_fact_kind::key_pressed, key, true,
                        "I5: A baixou e nenhum key_pressed(letter_a) chegou")) {
        return false;
    }
    f.harness.count = 0;
    wayland_window_adapter other;
    if (!open_other_window(f, other, "wl_keyboard_test (outra janela, I5)")) {
        return false;
    }
    const bool lost = pump_until(f.display, [&] {
        return saw(f.harness, input_fact_kind::focus_lost, gltfx_physical_key::unknown);
    });
    const bool ok = lost && check_key_edge(f.input, key, false);
    if (!lost) {
        fail("I5: a janela nao perdeu o foco para a outra");
    }
    // The key up goes to the other window now; this window must not see a second release.
    guard.release();
    close_other_window(f, other);
    return ok && pump_for(f.display, k_settle_ms);
}

// I6: a key held across a focus change is ignored until released. It went down while the other
// window had the focus, so this window must see no press; when the focus comes back with the key
// still held (the enter lists it), it must not become a press or stay down; its release is not a
// press either.
bool case_key_held_across_focus_change(fixture &f) {
    const gltfx_physical_key key = gltfx_physical_key::letter_a;
    f.harness.count = 0;
    wayland_window_adapter other;
    if (!open_other_window(f, other, "wl_keyboard_test (outra janela, I6)")) {
        return false;
    }
    if (!pump_until(f.display, [&] {
            return saw(f.harness, input_fact_kind::focus_lost, gltfx_physical_key::unknown);
        })) {
        fail("I6: a janela nao perdeu o foco para a outra");
        close_other_window(f, other);
        return false;
    }
    key_down_guard guard(f.injector, k_evdev_key_a);
    guard.press();
    if (!pump_for(f.display, k_settle_ms)) {
        close_other_window(f, other);
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    if (f.input.step().key_presses(key) != 0) {
        fail("I6: a tecla apertada na outra janela chegou a esta");
        close_other_window(f, other);
        return false;
    }
    f.harness.count = 0;
    close_other_window(f, other);
    if (!pump_until(f.display, [&] {
            return saw(f.harness, input_fact_kind::focus_gained, gltfx_physical_key::unknown);
        })) {
        fail("I6: o foco nao voltou para esta janela");
        return false;
    }
    if (!pump_for(f.display, k_settle_ms)) {
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    if (f.input.step().key_presses(key) != 0 || f.input.step().key_is_down(key)) {
        fail("I6: a tecla que ja estava abaixada no retorno do foco virou press ou ficou abaixada");
        return false;
    }
    guard.release();
    if (!pump_for(f.display, k_settle_ms)) {
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    if (f.input.step().key_presses(key) != 0) {
        fail("I6: a soltura de uma tecla que nao foi vista como press virou press");
        return false;
    }
    return true;
}

struct named_case {
    const char *name;
    bool (*run)(fixture &);
};

constexpr std::array<named_case, 6> k_cases{{
    {"I3 tecla A desce e sobe", &case_key_a},
    {"I3 duas teclas abaixadas ao mesmo tempo", &case_two_keys_at_once},
    {"I3 Shift esquerdo e direito", &case_shift_left_and_right},
    {"I7 tecla segurada repete e repeticao nao e press", &case_held_key_repeats},
    {"I5 foco perdido cancela a tecla segurada", &case_focus_lost_cancels_held_key},
    {"I6 tecla segurada atravessa a troca de foco e e ignorada",
     &case_key_held_across_focus_change},
}};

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
    wayland_display_adapter display;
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
    wayland_window_input window_input(state);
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
    wayland_window_adapter window;
    const wayland_window_desc desc{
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
    if (!pump_until(display, [&] {
            return saw(harness, input_fact_kind::focus_gained, gltfx_physical_key::unknown);
        })) {
        fail("sem focus_gained: o compositor nao deu foco de teclado a janela (ou o teclado nao "
             "existe)");
        return EXIT_FAILURE;
    }
    glintfx::container::fake_input_injector injector;
    if (!injector.connect()) {
        glintfx::container_fixture::checked_fprintf(stderr, "wl_keyboard_test: %s\n",
                                                    std::string(injector.refusal()).c_str());
        return EXIT_FAILURE;
    }
    fixture f{display, shell, seat, seats, window_input, harness, injector};
    int exit_code = EXIT_SUCCESS;
    std::size_t passed = 0;
    for (const named_case &c : k_cases) {
        harness.count = 0;
        if (!c.run(f)) {
            glintfx::container_fixture::checked_fprintf(
                stderr, "wl_keyboard_test: FAIL no caso: %s\n", c.name);
            exit_code = EXIT_FAILURE;
            break;
        }
        ok(c.name);
        ++passed;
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
            stdout, "wl_keyboard_test: OK - %zu de %zu casos\n", passed, k_cases.size());
    }
    return exit_code;
}
