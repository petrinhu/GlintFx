// SPDX-License-Identifier: AGPL-3.0-or-later
// wl_pointer_test.cpp - WL-POINTER (ordem-wl-entrada.md, section 3, promises I5, I9, I12, I13 and
// I17): the mouse of the nested KWin, through the real wayland layer.
//
// The public API delivers no input events yet (INPUT-EVENTS, W7), so the path under test is the
// internal one: the real seat, the real seat_input with its pointer adapter, and window_input on a
// real window. The fake-input injector sits on a second connection. The coordinate space of its
// move_to (output or window) is measured by the I13 run; move_pointer() is the single place that
// calls it.
//
// The pointer-open case (I12) runs in main(), before the table: it needs the injector to be
// connected only after the window is mapped. The table runs in order and the first failure stops
// the run with exit 1. Each case prints one "OK <case>" line when it passes, and the last line
// counts them. Every wait is for an event; the 5 s budget only reports what did not arrive. A
// pressed button is released on every exit path by button_down_guard, unless the case releases it
// itself and disarms the guard. The disconnect case (I5) is the last one of the table, because it
// disconnects the injector.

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
#include <glintfx/platform/input/input_event.hpp>

namespace {

constexpr std::uint32_t k_window_id = 1;
constexpr std::uint32_t k_window_id_2 = 2;
constexpr std::uint32_t k_window_width = 400; // ordem-wl-entrada.md, section 4, rule 3
constexpr std::uint32_t k_window_height = 300;
constexpr std::uint32_t k_cover_width = 100; // the second window, smaller, on top
constexpr std::uint32_t k_cover_height = 100;
// The corners of the first window the click may use: this many pixels inside each edge.
constexpr double k_corner_inset = 8.0;
// A cover this size cannot hide both opposite corners, so one of the two always stays free.
static_assert(static_cast<double>(k_cover_width) < k_window_width - 2.0 * k_corner_inset,
              "a cobertura cobriria os dois cantos opostos da janela 1");
static_assert(static_cast<double>(k_cover_height) < k_window_height - 2.0 * k_corner_inset,
              "a cobertura cobriria os dois cantos opostos da janela 1");
constexpr std::uint32_t k_shm_version = 1;
constexpr std::uint32_t k_evdev_btn_left = 272; // BTN_LEFT in linux/input-event-codes.h
constexpr int k_wait_seconds = 5;
constexpr int k_wait_slice_ms = 20;
constexpr int k_settle_ms = 300;

using glintfx::gltfx_mouse_button;
using glintfx::input_fact_kind;
using glintfx::platform::wayland_display_adapter;
using glintfx::platform::wayland_window_adapter;
using glintfx::platform::wayland_window_desc;
using glintfx::platform::wayland_window_input;

// Facts the seat delivered for the first window, plus the window input that turns them into the
// step the game reads.
struct pointer_harness {
    struct point {
        double x = 0.0;
        double y = 0.0;
    };
    wayland_window_input *window = nullptr;
    std::array<glintfx::input_fact, 64> facts{};
    std::size_t count = 0;
    // Output position of the first window, worked out from the enter at the output centre.
    point first_window_origin{};
    // Enters the second (covering) window received, counted apart from the first window's facts.
    std::size_t cover_enters = 0;
};

// Everything a case needs, owned by main.
struct fixture {
    wayland_display_adapter &display;
    glintfx::platform::wayland_shell_adapter &shell;
    glintfx::platform::wayland_seat_adapter &seat;
    glintfx::platform::seat_input &seats;
    wayland_window_input &input;
    pointer_harness &harness;
    glintfx::container::fake_input_injector &injector;
    // False once a case has disconnected the injector; main() then skips the injector's calls.
    bool injector_live = true;
};

void fail(const char *what) {
    glintfx::container_fixture::checked_fprintf(stderr, "wl_pointer_test: FAIL - %s\n", what);
}

void ok(const char *what) {
    glintfx::container_fixture::checked_fprintf(stdout, "wl_pointer_test: OK %s\n", what);
}

void record_fact(pointer_harness &self, const glintfx::input_fact &fact) noexcept {
    if (self.count < self.facts.size()) {
        self.facts[self.count] = fact;
        ++self.count;
    }
}

// Called from libwayland's C dispatch: noexcept, nothing here throws (GL-22).
void deliver(void *context, std::uint32_t window, const glintfx::input_fact &fact) noexcept {
    auto *self = static_cast<pointer_harness *>(context);
    if (window == k_window_id_2 && fact.kind == input_fact_kind::mouse_entered) {
        ++self->cover_enters;
    }
    if (window != k_window_id || self->window == nullptr) {
        return;
    }
    self->window->apply(fact);
    record_fact(*self, fact);
}

// The keyboard repeat is not part of this case; the sink still needs a function for it.
void repeat_changed(void *, std::uint32_t, glintfx::gltfx_duration) noexcept {}

// The seat's capability changes reach seat_input through the seat's route. Production does not
// wire this yet; this fixture wires it itself, so an injector that adds a device is seen.
void route_seat_change(void *context,
                       const glintfx::platform::seat_capabilities &capabilities) noexcept {
    static_cast<glintfx::platform::seat_input *>(context)->capabilities_changed(capabilities);
}

bool saw_kind(const pointer_harness &self, input_fact_kind kind) noexcept {
    for (std::size_t i = 0; i < self.count; ++i) {
        if (self.facts[i].kind == kind) {
            return true;
        }
    }
    return false;
}

bool saw_button(const pointer_harness &self, input_fact_kind kind,
                gltfx_mouse_button button) noexcept {
    for (std::size_t i = 0; i < self.count; ++i) {
        if (self.facts[i].kind == kind && self.facts[i].button == button) {
            return true;
        }
    }
    return false;
}

// The ONLY place that calls move_to. Its coordinate space (output or window) is what the I13 run
// measures; until then every case goes through here, so one change moves all of them.
void move_pointer(fixture &f, double x, double y) {
    glintfx::container_fixture::checked_fprintf(
        stdout, "wl_pointer_test: move_to pedido (%.1f, %.1f)\n", x, y);
    f.injector.move_to(x, y);
}

// The probe point of the drag cases: away from the centre, so the pointer leaves the window.
constexpr std::uint32_t k_wheel_vertical_axis = 0;
constexpr std::uint32_t k_wheel_horizontal_axis = 1;
constexpr double k_wheel_probe_value = 10.0;
constexpr double k_drag_probe_x = 1.0;
constexpr double k_drag_probe_y = 1.0;

// Index of the first fact of this kind and button, or k_no_fact when it did not arrive. The
// mouse_left fact carries button none, its default (input_fact.hpp).
constexpr std::size_t k_no_fact = static_cast<std::size_t>(-1);
std::size_t index_of(const pointer_harness &self, input_fact_kind kind,
                     gltfx_mouse_button button) noexcept {
    for (std::size_t i = 0; i < self.count; ++i) {
        if (self.facts[i].kind == kind && self.facts[i].button == button) {
            return i;
        }
    }
    return k_no_fact;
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

// Attaches a blank ARGB buffer of the given size, so the compositor maps the surface.
bool map_window(wayland_display_adapter &display, wl_surface *surface, std::uint32_t width,
                std::uint32_t height) {
    const glintfx::platform::wayland_global *global = display.globals().find_by_interface("wl_shm");
    if (global == nullptr) {
        return false;
    }
    glintfx::gltfx_rslt<void *> bound = display.bind(*global, wl_shm_interface, k_shm_version);
    if (bound.has_error()) {
        return false;
    }
    auto *shm = static_cast<wl_shm *>(bound.value());
    const std::size_t bytes = std::size_t{width} * height * 4;
    const int fd = memfd_create("wl_pointer_test", 0);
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
        pool, 0, static_cast<std::int32_t>(width), static_cast<std::int32_t>(height),
        static_cast<std::int32_t>(width * 4), WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    if (buffer == nullptr) {
        return false;
    }
    wl_surface_attach(surface, buffer, 0, 0);
    wl_surface_damage(surface, 0, 0, static_cast<std::int32_t>(width),
                      static_cast<std::int32_t>(height));
    wl_surface_commit(surface);
    return true;
}

// Releases an injected button when it leaves scope, unless the case released it, or disarmed the
// guard because the library's own release is what the case measures.
class button_down_guard {
  public:
    button_down_guard(glintfx::container::fake_input_injector &injector, std::uint32_t code)
        : m_injector(injector), m_code(code) {}
    ~button_down_guard() {
        if (m_armed) {
            m_injector.button(m_code, false);
        }
    }
    button_down_guard(const button_down_guard &) = delete;
    button_down_guard &operator=(const button_down_guard &) = delete;
    void press() {
        m_injector.button(m_code, true);
        m_armed = true;
    }
    void release() {
        m_injector.button(m_code, false);
        m_armed = false;
    }
    // Forgets the button without sending a release: the case disconnects the injector instead.
    void disarm() { m_armed = false; }

  private:
    glintfx::container::fake_input_injector &m_injector;
    std::uint32_t m_code;
    bool m_armed = false;
};

// Opens the second window on the same seat, smaller, maps it, and gives it the focus. Removes its
// entry from the seat and closes it on every exit path, once it has been added.
class cover_window_guard {
  public:
    cover_window_guard(fixture &f, wayland_window_adapter &other) : m_f(f), m_other(other) {}
    ~cover_window_guard() {
        if (m_added) {
            m_f.seats.remove_window(m_other.surface());
        }
        m_other.close();
    }
    cover_window_guard(const cover_window_guard &) = delete;
    cover_window_guard &operator=(const cover_window_guard &) = delete;

    bool open() {
        const wayland_window_desc desc{
            .logical_width = k_cover_width,
            .logical_height = k_cover_height,
            .title = "wl_pointer_test (janela por cima, I13)",
            .application_id = "org.glintfx.wl_pointer_test",
        };
        if (m_other.open(m_f.display, m_f.shell, desc).has_error() ||
            !map_window(m_f.display, m_other.surface(), k_cover_width, k_cover_height) ||
            !m_f.seats.add_window(m_other.surface(), k_window_id_2)) {
            fail("a janela de cobertura nao abriu, nao mapeou ou nao entrou no seat");
            return false;
        }
        m_added = true;
        return true;
    }

  private:
    fixture &m_f;
    wayland_window_adapter &m_other;
    bool m_added = false;
};

// Moves the pointer to the centre of the output and waits for the FIRST window to report
// mouse_entered. The compositor sends the enter to the topmost surface under the pointer only, so
// an enter on the first window means the centre is not covered by another window. Run before the
// cover window opens. The logical position of that enter is the pointer's place inside the first
// window, so the output position of the window's origin is the centre minus it. That assumes
// move_to takes output coordinates, which is what the I13 run measures; the origin is printed so
// the run shows it.
bool point_at_centre_of_first_window(fixture &f) {
    // Starts from the probe point, outside both windows, whatever the previous case left. A
    // pointer already inside the first window moves to the centre with no new enter, so every
    // case that calls this function must find the pointer outside first. No caller holds a button
    // down when it calls this.
    move_pointer(f, k_drag_probe_x, k_drag_probe_y);
    if (!pump_for(f.display, k_settle_ms)) {
        return false;
    }
    // The fact list and the step both start here: the step accumulates events from the last
    // close, so the probe's leave must not be counted by the case that follows.
    f.input.close_step(glintfx::gltfx_now());
    f.harness.count = 0;
    const double centre_x = f.injector.width() / 2.0;
    const double centre_y = f.injector.height() / 2.0;
    move_pointer(f, centre_x, centre_y);
    if (!pump_until(f.display,
                    [&] { return saw_kind(f.harness, input_fact_kind::mouse_entered); })) {
        fail("I13: o ponteiro no centro da saida nao entrou na primeira janela. Duas causas "
             "possiveis: a janela de cobertura esta por cima do centro, ou o ponteiro ja estava "
             "dentro da primeira janela e o movimento nao gera entrada nova");
        return false;
    }
    for (std::size_t i = 0; i < f.harness.count; ++i) {
        if (f.harness.facts[i].kind == input_fact_kind::mouse_entered) {
            const auto p = f.harness.facts[i].logical_position;
            f.harness.first_window_origin = {centre_x - static_cast<double>(p.x),
                                             centre_y - static_cast<double>(p.y)};
            glintfx::container_fixture::checked_fprintf(
                stdout,
                "wl_pointer_test: entrada recebida na janela 1 em (%.1f, %.1f) posicao logica\n",
                static_cast<double>(p.x), static_cast<double>(p.y));
            glintfx::container_fixture::checked_fprintf(
                stdout, "wl_pointer_test: origem calculada da janela 1 (%.1f, %.1f) na saida\n",
                f.harness.first_window_origin.x, f.harness.first_window_origin.y);
            break;
        }
    }
    const auto &o = f.harness.first_window_origin;
    const bool probe_inside = k_drag_probe_x >= o.x && k_drag_probe_x < o.x + k_window_width &&
                              k_drag_probe_y >= o.y && k_drag_probe_y < o.y + k_window_height;
    if (probe_inside) {
        fail("I13: o ponto de partida (1, 1) cai dentro da primeira janela; os casos nao partem "
             "de fora");
        return false;
    }
    return true;
}

// Moves the pointer to one of the two opposite corners of the first window (k_corner_inset inside),
// after the cover window is up, and keeps the first one that enters the first window. Before each
// try the pointer goes to the probe point, so every try starts outside the corner. Each try prints
// which window got the enter: the first window, the cover, or neither.
bool point_at_a_corner_of_first_window(fixture &f) {
    const pointer_harness::point origin = f.harness.first_window_origin;
    const std::array<pointer_harness::point, 2> corners{{
        {origin.x + k_corner_inset, origin.y + k_corner_inset},
        {origin.x + k_window_width - k_corner_inset, origin.y + k_window_height - k_corner_inset},
    }};
    for (std::size_t i = 0; i < corners.size(); ++i) {
        move_pointer(f, k_drag_probe_x, k_drag_probe_y);
        if (!pump_for(f.display, k_settle_ms)) {
            return false;
        }
        f.harness.count = 0;
        const std::size_t covers_before = f.harness.cover_enters;
        move_pointer(f, corners[i].x, corners[i].y);
        (void)pump_until(f.display, [&] {
            return saw_kind(f.harness, input_fact_kind::mouse_entered) ||
                   f.harness.cover_enters > covers_before;
        });
        const bool in_first = saw_kind(f.harness, input_fact_kind::mouse_entered);
        const bool in_cover = f.harness.cover_enters > covers_before;
        glintfx::container_fixture::checked_fprintf(
            stdout,
            "wl_pointer_test: tentativa %zu no canto (%.1f, %.1f): janela 1 %s, janela de "
            "cobertura %s\n",
            i + 1, corners[i].x, corners[i].y, in_first ? "entrou" : "nao entrou",
            in_cover ? "entrou" : "nao entrou");
        if (in_first) {
            return true;
        }
    }
    fail("I13: nenhum canto por dentro da janela 1 entrou nela (as duas tentativas caíram na "
         "janela de cobertura ou fora da janela 1)");
    return false;
}

// Prints every event of the step, so a failed check shows what the step really held.
void print_step_events(const glintfx::input_step &step) {
    for (const glintfx::gltfx_input_event &event : step.events()) {
        glintfx::container_fixture::checked_fprintf(
            stdout, "wl_pointer_test: evento kind=%u button=%u canceled=%d\n",
            static_cast<unsigned>(event.kind), static_cast<unsigned>(event.mouse_button),
            event.canceled ? 1 : 0);
    }
}

// How many facts of this kind the harness holds, and the index of the first one.
std::size_t count_kind(const pointer_harness &self, input_fact_kind kind) noexcept {
    std::size_t n = 0;
    for (std::size_t i = 0; i < self.count; ++i) {
        if (self.facts[i].kind == kind) {
            ++n;
        }
    }
    return n;
}

std::size_t first_kind(const pointer_harness &self, input_fact_kind kind) noexcept {
    for (std::size_t i = 0; i < self.count; ++i) {
        if (self.facts[i].kind == kind) {
            return i;
        }
    }
    return k_no_fact;
}

// I13, as the plan states it: the library does not drop the click that brings a window to the
// front, when the system delivers it. The mouse (position, enter, leave, buttons) does not depend
// on the keyboard focus, and the order between that click and focus_gained is not promised.
// This case proves that a click on a window with no keyboard focus is listed: the press of the
// left button, and its release, without a cancel. focus_gained may come once, before or after
// the press; the order seen is printed.
// What this case does NOT prove: that a click without focus is dropped on the discard path. On
// this compositor focus_gained arrives before the press, so the container never delivers a
// click with no focus. That discard is proven by the unit case a_click_without_focus_is_listed
// in tests/input_step_test.cpp, with the fact delivered by the handler.
bool case_a_click_without_focus_is_listed(fixture &f) {
    f.harness.count = 0;

    // Before the cover: the centre gives the origin of the first window, from its enter.
    if (!point_at_centre_of_first_window(f)) {
        return false;
    }

    wayland_window_adapter other;
    cover_window_guard cover(f, other);
    if (!cover.open()) {
        return false;
    }
    if (!pump_until(f.display, [&] { return saw_kind(f.harness, input_fact_kind::focus_lost); })) {
        fail("I13: a primeira janela nao perdeu o foco para a de cobertura");
        return false;
    }

    // The click, on a corner of the first window the cover does not hide. Before it, a closed
    // step must show that the first window has no keyboard focus.
    if (!point_at_a_corner_of_first_window(f)) {
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    if (f.input.step().has_focus()) {
        fail("I13: a primeira janela ainda tem o foco do teclado antes do clique; o caso nao prova "
             "clique sem foco");
        return false;
    }
    f.harness.count = 0;
    button_down_guard guard(f.injector, k_evdev_btn_left);
    guard.press();
    if (!pump_until(f.display, [&] {
            return saw_button(f.harness, input_fact_kind::mouse_button_pressed,
                              gltfx_mouse_button::left);
        })) {
        fail(
            "I13: o clique sem foco nao chegou como mouse_button_pressed(left) na primeira janela");
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    const glintfx::input_step &down = f.input.step();
    if (down.button_presses(gltfx_mouse_button::left) != 1 ||
        !down.button_is_down(gltfx_mouse_button::left) || !down.mouse_is_inside_window()) {
        fail("I13: o passo do clique sem foco nao tem um press de esquerdo, abaixado, com o "
             "mouse dentro da janela");
        return false;
    }

    guard.release();
    if (!pump_until(f.display, [&] {
            return saw_button(f.harness, input_fact_kind::mouse_button_released,
                              gltfx_mouse_button::left);
        })) {
        fail("I13: a soltura do clique sem foco nao chegou como mouse_button_released(left)");
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    const glintfx::input_step &up = f.input.step();
    if (up.button_releases(gltfx_mouse_button::left) != 1 ||
        up.button_is_down(gltfx_mouse_button::left) ||
        up.button_canceled_releases(gltfx_mouse_button::left) != 0) {
        fail("I13: a soltura do clique sem foco veio cancelada, ou sem o release de esquerdo");
        return false;
    }
    // focus_gained: at most once from the press to the release, in either order; the release above
    // has already been checked for a cancel, so the focus gain did not cancel it.
    const std::size_t gained = count_kind(f.harness, input_fact_kind::focus_gained);
    if (gained > 1) {
        fail("I13: o focus_gained chegou mais de uma vez no clique sem foco");
        return false;
    }
    const std::size_t press_at =
        index_of(f.harness, input_fact_kind::mouse_button_pressed, gltfx_mouse_button::left);
    const std::size_t gained_at = first_kind(f.harness, input_fact_kind::focus_gained);
    if (gained == 0) {
        glintfx::container_fixture::checked_fprintf(
            stdout, "wl_pointer_test: I13 ordem do foco: sem focus_gained neste clique\n");
    } else if (gained_at < press_at) {
        glintfx::container_fixture::checked_fprintf(
            stdout, "wl_pointer_test: I13 ordem do foco: focus_gained antes do press\n");
    } else {
        glintfx::container_fixture::checked_fprintf(
            stdout, "wl_pointer_test: I13 ordem do foco: focus_gained depois do press\n");
    }
    return pump_for(f.display, k_settle_ms);
}

// C2 (I9): the drag. Press in the centre, go out to the probe point, and the left button stays
// down: mouse_left must NOT arrive while it is held, and must arrive after the release.
bool case_mouse_left_waits_for_the_last_release(fixture &f) {
    f.harness.count = 0;
    if (!point_at_centre_of_first_window(f)) {
        return false;
    }
    button_down_guard guard(f.injector, k_evdev_btn_left);
    guard.press();
    if (!pump_until(f.display, [&] {
            return saw_button(f.harness, input_fact_kind::mouse_button_pressed,
                              gltfx_mouse_button::left);
        })) {
        fail("I9: o aperto do esquerdo no centro não chegou");
        return false;
    }
    move_pointer(f, k_drag_probe_x, k_drag_probe_y);
    if (!pump_for(f.display, k_settle_ms)) {
        return false;
    }
    if (saw_kind(f.harness, input_fact_kind::mouse_left)) {
        fail("I9: mouse_left chegou com o botão ainda abaixado");
        return false;
    }
    guard.release();
    if (!pump_until(f.display, [&] { return saw_kind(f.harness, input_fact_kind::mouse_left); })) {
        fail("I9: mouse_left não chegou depois da soltura");
        return false;
    }
    const std::size_t up =
        index_of(f.harness, input_fact_kind::mouse_button_released, gltfx_mouse_button::left);
    const std::size_t left =
        index_of(f.harness, input_fact_kind::mouse_left, gltfx_mouse_button::none);
    if (up == k_no_fact || left == k_no_fact || left < up) {
        fail("I9: a ordem entre a soltura e o mouse_left saiu trocada");
        return false;
    }
    return pump_for(f.display, k_settle_ms);
}

// C3 (I9): during the same drag, the window still says the mouse is inside, with the button down,
// and the pixel position reported for the window is outside it (x or y negative).
bool case_mouse_stays_inside_during_a_drag(fixture &f) {
    f.harness.count = 0;
    if (!point_at_centre_of_first_window(f)) {
        return false;
    }
    button_down_guard guard(f.injector, k_evdev_btn_left);
    guard.press();
    if (!pump_until(f.display, [&] {
            return saw_button(f.harness, input_fact_kind::mouse_button_pressed,
                              gltfx_mouse_button::left);
        })) {
        fail("I9 arraste: o aperto do esquerdo no centro não chegou");
        return false;
    }
    move_pointer(f, k_drag_probe_x, k_drag_probe_y);
    if (!pump_for(f.display, k_settle_ms)) {
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    const glintfx::input_step &during = f.input.step();
    if (!during.button_is_down(gltfx_mouse_button::left) || !during.mouse_is_inside_window()) {
        fail("I9 arraste: durante o arraste o mouse saiu da janela ou o botão soltou sozinho");
        return false;
    }
    const auto position = during.mouse_pixel_position();
    if (!(position.x < 0.0F || position.y < 0.0F)) {
        fail("I9 arraste: a posição do mouse durante o arraste não ficou fora da janela (x e y "
             "não negativos)");
        return false;
    }
    guard.release();
    return pump_for(f.display, k_settle_ms);
}

// C6 (I13): the wheel with focus and the mouse over the window is listed, with notches. The window
// must have the focus before the wheel turns. Positive vertical input gives negative y (I17: on
// Wayland a negative vertical value is the wheel turned away from the user).
bool wait_for_first_window_focus(fixture &f) {
    return pump_until(f.display, [&] {
        f.input.close_step(glintfx::gltfx_now());
        return f.input.step().has_focus();
    });
}

bool case_the_wheel_with_focus_and_the_mouse_over_the_window_is_listed(fixture &f) {
    f.harness.count = 0;
    if (!point_at_centre_of_first_window(f)) {
        return false;
    }
    if (!wait_for_first_window_focus(f)) {
        fail("I13 roda: a primeira janela nao recuperou o foco antes da roda, e o caso nao prova "
             "roda com foco");
        return false;
    }
    f.harness.count = 0;
    f.injector.wheel(k_wheel_vertical_axis, k_wheel_probe_value);
    if (!pump_until(f.display,
                    [&] { return saw_kind(f.harness, input_fact_kind::wheel_scrolled); })) {
        fail("I13 roda: a roda com foco e o mouse sobre a janela não chegou");
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    const bool sign_ok = f.input.step().wheel_notches_this_step().y < 0.0F;
    if (!sign_ok) {
        fail("I13 roda: a roda vertical positiva não deu y negativo (convenção do Wayland, I17)");
        return false;
    }
    return true;
}

// C7 (I17): the horizontal wheel keeps its sign, so a positive input comes out positive.
bool case_horizontal_wheel_keeps_its_sign(fixture &f) {
    f.harness.count = 0;
    if (!point_at_centre_of_first_window(f)) {
        return false;
    }
    if (!wait_for_first_window_focus(f)) {
        fail("I17 horizontal: a primeira janela nao recuperou o foco antes da roda");
        return false;
    }
    f.injector.wheel(k_wheel_horizontal_axis, k_wheel_probe_value);
    if (!pump_until(f.display,
                    [&] { return saw_kind(f.harness, input_fact_kind::wheel_scrolled); })) {
        fail("I17 horizontal: a roda horizontal não chegou");
        return false;
    }
    f.input.close_step(glintfx::gltfx_now());
    const bool sign_ok = f.input.step().wheel_notches_this_step().x > 0.0F;
    if (!sign_ok) {
        fail("I17 horizontal: a roda horizontal positiva não deu x positivo");
        return false;
    }
    return true;
}

// C1 (I5, mouse), LAST: the mouse goes away with the left button down. The fixture's own injector
// presses it and disconnects with the button down, so the release can only come from the library:
// a canceled release of the left button must be listed BEFORE mouse_left. The guard is disarmed
// before the disconnect, so nothing here sends a release. Whether a disconnect is what takes the
// pointer away on this compositor is what the I13 run measures.
bool case_a_mouse_that_goes_away_cancels_the_button_before_mouse_left(fixture &f) {
    f.harness.count = 0;
    if (!point_at_centre_of_first_window(f)) {
        return false;
    }
    button_down_guard guard(f.injector, k_evdev_btn_left);
    guard.press();
    if (!pump_until(f.display, [&] {
            return saw_button(f.harness, input_fact_kind::mouse_button_pressed,
                              gltfx_mouse_button::left);
        })) {
        fail("I5 mouse: o aperto do esquerdo não chegou");
        return false;
    }
    guard.disarm();
    f.injector.disconnect();
    f.injector_live = false;
    if (!pump_until(f.display, [&] { return saw_kind(f.harness, input_fact_kind::mouse_left); })) {
        fail("I5 mouse: o mouse saiu com o botão abaixado e mouse_left não chegou");
        return false;
    }
    // The canceled release is made by input_step when it closes the step, not by the seat, so the
    // check reads the step's event list after the close: the fact list has no such release.
    f.input.close_step(glintfx::gltfx_now());
    const glintfx::input_step &gone = f.input.step();
    std::size_t canceled = k_no_fact;
    std::size_t left = k_no_fact;
    const auto events = gone.events();
    for (std::size_t i = 0; i < events.size(); ++i) {
        if (events[i].kind == glintfx::gltfx_input_event_kind::mouse_button_released &&
            events[i].mouse_button == gltfx_mouse_button::left && events[i].canceled &&
            canceled == k_no_fact) {
            canceled = i;
        }
        // The mouse_left fact is listed as mouse_exited: the event list names the leave that way.
        if (events[i].kind == glintfx::gltfx_input_event_kind::mouse_exited && left == k_no_fact) {
            left = i;
        }
    }
    if (gone.button_canceled_releases(gltfx_mouse_button::left) != 1 ||
        gone.button_is_down(gltfx_mouse_button::left) || canceled == k_no_fact ||
        left == k_no_fact || canceled > left) {
        print_step_events(gone);
        fail("I5 mouse: a soltura cancelada do esquerdo não veio antes do mouse_left, ou o "
             "botão ficou abaixado (lista de eventos impressa acima)");
        return false;
    }
    return pump_for(f.display, k_settle_ms);
}

struct named_case {
    const char *name;
    bool (*run)(fixture &);
};

// Order matters: the disconnect case (I5) is last.
constexpr std::array<named_case, 6> k_cases{{
    {"I13 clique sem foco chega na janela sob o mouse", &case_a_click_without_focus_is_listed},
    {"I9 o esquerdo espera a última soltura", &case_mouse_left_waits_for_the_last_release},
    {"I9 o mouse fica dentro durante o arraste", &case_mouse_stays_inside_during_a_drag},
    {"I13 roda com foco e mouse sobre a janela chega",
     &case_the_wheel_with_focus_and_the_mouse_over_the_window_is_listed},
    {"I17 roda horizontal mantém o sinal", &case_horizontal_wheel_keeps_its_sign},
    {"I5 mouse: o mouse sai com o botão abaixado",
     &case_a_mouse_that_goes_away_cancels_the_button_before_mouse_left},
}};
} // namespace

int main(int argc, char *const *argv) {
    // Optional argument: 0 runs only the I12 pointer check; 1 to 6 runs only that entry of the
    // table, in order. Without an argument every check runs. The runner calls this once per number,
    // so one failing case does not hide the others.
    constexpr std::size_t k_all_cases = static_cast<std::size_t>(-1);
    std::size_t only = k_all_cases;
    if (argc > 1) {
        char *end = nullptr;
        const long requested = std::strtol(argv[1], &end, 10);
        if (end == argv[1] || *end != '\0' || requested < 0 ||
            static_cast<std::size_t>(requested) > k_cases.size()) {
            fail("argumento invalido: use 0 (I12) ou um numero de 1 a 6 (ordem da tabela)");
            return EXIT_FAILURE;
        }
        only = static_cast<std::size_t>(requested);
    }
    const bool run_i12 = only == k_all_cases || only == 0;
    // k_all_cases is the largest size_t, so `only >= 1` already covers "every check".
    const bool run_table = only >= 1;

    // The container facts come FIRST. Outside the test container nothing below opens (no
    // display, no window, no seat): a run on the live session refuses here and touches nothing.
    std::string refusal;
    if (!glintfx::container::test_container_facts_ok(refusal)) {
        glintfx::container_fixture::checked_fprintf(stderr, "wl_pointer_test: %s\n",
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
    pointer_harness harness;
    harness.window = &window_input;
    glintfx::platform::seat_input seats(glintfx::platform::input_fact_sink{
        .context = &harness, .deliver = &deliver, .repeat_changed = &repeat_changed});
    seats.attach(seat.native_seat());
    seats.open_cursor(display, shell.compositor());
    // Same route as the keyboard test: the capability events reach seat_input through the seat.
    seat.set_change_route(glintfx::platform::seat_change_route{&seats, &route_seat_change});
    wayland_window_adapter window;
    const wayland_window_desc desc{
        .logical_width = k_window_width,
        .logical_height = k_window_height,
        .title = "wl_pointer_test",
        .application_id = "org.glintfx.wl_pointer_test",
    };
    if (window.open(display, shell, desc).has_error()) {
        fail("window.open()");
        return EXIT_FAILURE;
    }
    if (!map_window(display, window.surface(), k_window_width, k_window_height)) {
        fail("map_window(): wl_shm buffer or attach failed");
        return EXIT_FAILURE;
    }
    if (!seats.add_window(window.surface(), k_window_id)) {
        fail("seat_input.add_window() refused the window");
        return EXIT_FAILURE;
    }
    if (!pump_until(display, [&] { return saw_kind(harness, input_fact_kind::focus_gained); })) {
        fail("sem focus_gained: o compositor nao deu foco a janela (ou o teclado nao existe)");
        return EXIT_FAILURE;
    }

    // I12: the pointer must come to exist after the window maps, when the injector connects. If
    // the pointer is already open before the injector connects, this run does not prove that: it
    // is a declared lacuna, and nothing is counted for it.
    const bool pointer_was_open = seats.pointer_open();
    glintfx::container::fake_input_injector injector;
    if (!injector.connect()) {
        glintfx::container_fixture::checked_fprintf(stderr, "wl_pointer_test: %s\n",
                                                    std::string(injector.refusal()).c_str());
        return EXIT_FAILURE;
    }
    std::size_t passed = 0;
    std::size_t total = 0;
    if (run_i12) {
        if (pointer_was_open) {
            glintfx::container_fixture::checked_fprintf(
                stdout,
                "wl_pointer_test: LACUNA I12 o mouse aparece depois de a janela mapear: o "
                "ponteiro ja estava aberto antes do injetor, e este caso nao se prova nesta "
                "execucao\n");
        } else {
            ++total;
            if (!pump_until(display, [&] { return seats.pointer_open(); })) {
                fail("I12: o mouse nao apareceu depois de o injetor conectar, com a janela ja "
                     "mapeada");
                return EXIT_FAILURE;
            }
            ok("I12 o mouse aparece depois de a janela mapear");
            ++passed;
        }
    }
    if (run_table) {
        total += only == k_all_cases ? k_cases.size() : 1;
    }

    fixture f{display, shell, seat, seats, window_input, harness, injector};
    int exit_code = EXIT_SUCCESS;
    for (std::size_t i = 0; run_table && i < k_cases.size(); ++i) {
        const named_case &c = k_cases[i];
        if (only != k_all_cases && only != i + 1) {
            continue;
        }
        harness.count = 0;
        if (!c.run(f)) {
            glintfx::container_fixture::checked_fprintf(
                stderr, "wl_pointer_test: FAIL no caso: %s\n", c.name);
            exit_code = EXIT_FAILURE;
            break;
        }
        ok(c.name);
        ++passed;
    }
    // Only an injector still connected gets the final release; the I5 case disconnects it itself.
    if (f.injector_live) {
        injector.button(k_evdev_btn_left, false);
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
            stdout, "wl_pointer_test: OK - %zu de %zu casos\n", passed, total);
    }
    return exit_code;
}
