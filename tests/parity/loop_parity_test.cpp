// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/time.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/gl/gfx_option.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/loop/loop_bind.hpp>
#include <glintfx/platform/loop/loop_context_mark.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "harness/checked_stdio.hpp"

using glintfx::test::checked_fprintf;
using glintfx::test::checked_setvbuf;

// loop_parity_test.cpp - LOOP-RUN fatia 8, sub-fatia S4 (docs/plano-
// loop-callbacks.md / docs/plano-loop-callbacks.md sec. S4.4-
// S4.6, GODS_LAWS.md GL-04): ONE file, ONLY the public API
// (glintfx::gltfx_display/gltfx_window/gltfx_gl_context/gltfx_loop),
// NO #if of any kind, no harness - the SAME shape window_parity_test.
// cpp and gl_context_parity_test.cpp (this same directory) already
// use, and the SAME P-0 mechanism (tests/tools/check_test_parity.py):
// the Windows side links this file into a plain add_executable()/
// add_test() target (tests/CMakeLists.txt, if(WIN32)), the Linux side
// stages and runs it as a container fixture of this EXACT name
// (tests/container/prepare_arch_ports_fixture.sh, Containerfile, the
// wayland-container job of .github/workflows/ci.yml) - ctest itself is
// the only thing that differs, never the source.
//
// WHY THIS FILE EXISTS AT ALL: every promise of include/glintfx/
// platform/loop/loop.hpp used to be proven ONLY against the pure atoms
// underneath it (frame_tick_state, frame_cap_schedule, loop_callbacks_
// validation) or against the engine template with fake ports. Nothing
// in the whole suite ever opened a real display, a real window and a
// real graphics context and drove gltfx_loop THROUGH THE PACKAGED
// LIBRARY BOUNDARY (.so/.dll) - so the WIRING between facade and atom
// was, measurably, untested. That is the entire subject of this file.
//
// THE CRITERION IS FIXED HERE, BEFORE THE DATA EXISTS (sec. S4.4,
// GODS_LAWS.md L-43) - three kinds of line, never confused:
//   - ASSERTED EQUAL on both systems: the twenty-seven check() call sites
//     below, each printing its own "camada 2" verdict line (sec.
//     S4.5's own two-layer report: raw numbers first, then one line
//     per assertion with the criterion spelled out, so a reviewer
//     reads the verdict in the log without recomputing anything).
//   - MEASURED, PRINTED, NEVER ASSERTED EQUAL (sec. S4.5, each with
//     its own line in tests/measured_exceptions.txt, added in this
//     same commit): mean_step_ns, max_step_ns, rendered_frames,
//     cap30_wall_ms.
//   - PLAIN DIAGNOSTIC TEXT: everything else, read by a human.
//
// WHAT THIS FILE DELIBERATELY DOES NOT PROVE (sec. S4.3, declared
// here so nobody infers coverage from an absence):
//   - A real graphics board, and vsync locked to a real monitor: both
//     executors render in software (llvmpipe on Linux, the Mesa
//     opengl32.dll placed beside the test binaries on Windows). The
//     beat P7 warns about when a frame cap equals the refresh rate is
//     NOT measured anywhere.
//   - Focus loss and occlusion by ANOTHER window: neither executor
//     provokes either one. Declared absence, never "proven identical".
//   - open() refusing by the names "display" and "window" (P10): now
//     ASSERTED by the P10 block below, with the same husk technique as
//     "context": the display or window handle is moved out, open() is
//     called, and the handle is moved straight back before any other
//     assertion runs. Each refusal is asserted by name, and the order
//     display-before-window is asserted too. All four cells print OK in
//     the CI run of main that includes PR #354 (gh run 51588010634, 27
//     of 27 assertions evaluated). "context" was measured live earlier:
//     the Linux wayland-container step of ci.yml runs this file, and the
//     Windows side measured it in an earlier commit (gh run 34975391524).
//   - A moved-from gltfx_loop handed to set_callbacks()/step(): that
//     is an assert() in Debug and undefined behaviour in Release,
//     provable only from a subprocess fixture. Item LOOP-MOVED-FROM-
//     LIVE, not this file.
//   - P3's internal ORDER inside one step(): there is no public getter
//     for a window title, so "set it on tick k, read it back on tick
//     k+1" is not expressible through the public API. The set_title()
//     call below therefore asserts only that the window stays usable
//     mid-loop; the ORDER itself stays proven by the engine's own
//     tests, and stays declared in the portability matrix.
//
// EVERY TEXT LITERAL IN THIS FILE IS PLAIN ASCII, ON PURPOSE: this
// same source is compiled by MSVC on the Windows side, this project
// passes no /utf-8 flag (cmake/), and a non-ASCII byte in a narrow
// literal would raise C4819 - escalated to an error by /WX (cmake/
// GlintfxCompileOptions.cmake). The Portuguese words below are
// therefore unaccented, exactly as every other fixture of this family
// already writes them.

namespace {

// ---------------------------------------------------------------
// GL entry points declared by hand, <GL/gl.h> never linked (GODS_
// LAWS.md GL-07) - resolved through gltfx_gl_context::proc_address()
// itself, the SAME technique gl_context_parity_test.cpp (this same
// directory) already documents at length.
// ---------------------------------------------------------------
using gl_enum = unsigned int;
using gl_float = float;

constexpr gl_enum k_gl_color_buffer_bit = 0x00004000;

using gl_clear_color_fn = void (*)(gl_float, gl_float, gl_float, gl_float);
using gl_clear_fn = void (*)(gl_enum);

gl_clear_color_fn g_clear_color = nullptr;
gl_clear_fn g_clear = nullptr;

// PRESENT-EMPTY-FRAME (D-W8-55/56, platform/gl/context.hpp item 2): a present() that reaches the
// driver with nothing drawn since the previous presentation may be refused, so EVERY present() in
// this file follows this draw, the ceiling loops included. A clear is enough.
void draw_clear_frame() {
    g_clear_color(0.1F, 0.2F, 0.3F, 1.0F);
    g_clear(k_gl_color_buffer_bit);
}

// ---------------------------------------------------------------
// The verdict ledger (sec. S4.4's own last row, GODS_LAWS.md GL-40's
// own non-empty-sweep floor). k_planned_assertions is a CONSTANT, not
// a running total: a run that aborts early prints a number SMALLER
// than it, and that mismatch is itself a reproval - "18 de 18
// avaliadas" on one system and "4 de 18" on the other is exactly the
// silent coverage loss this floor exists to make loud.
// ---------------------------------------------------------------
// LOOP-FIRST-TICK-ELAPSED (13/09/2026): 18 -> 19, the new
// elapsed_do_segundo_tique_mede_de_verdade check (L-40 global: this
// constant IS the floor, so it moves the instant a check is added).
// LOOP-RUN, INSTRUMENTAR O TETO (15/09/2026, plano espera-win32.md sec.
// 5.2 item 1): 19 -> 20, the new cap30_opcao_lida check (leitura de
// volta da opcao de teto, separa a hipotese H2-A por conta propria).
// GFX-PRESET, P4 (D-A68): 20 -> 22, the two cells of the 30 fps cap that comes from
// `preset = power_saving` instead of a hand-set frame_rate_cap: preset_cap30_opcao_lida and
// preset_cap30_wall_ms.
// LOOP-OPEN-VALIDATION-GAP (21/12/2026): 22 -> 25, the three P10 cells
// recusa_open_janela_fechada, recusa_open_display_fechado and
// recusa_open_display_antes_de_janela.
constexpr int k_planned_assertions = 27;

int g_assertions_evaluated = 0;
int g_assertions_failed = 0;

// One assertion, one printed verdict line, always - the "camada 2" of
// sec. S4.5's own two-layer report. NEVER returns early out of main():
// every one of the twenty-seven has to be evaluated on BOTH systems for
// the counts to be comparable, so a failure is recorded and execution
// continues wherever continuing is physically possible.
void check(const char *key, bool condition, const char *criterion, const std::string &observed) {
    ++g_assertions_evaluated;
    if (!condition) {
        ++g_assertions_failed;
    }
    checked_fprintf(stdout, "loop_parity_test: %s=%s (criterio %s) %s\n", key, observed.c_str(),
                    criterion, condition ? "OK" : "FALHOU");
}

// The scope line MUST survive every exit path, including the early
// `return EXIT_FAILURE` sites below that fire when the environment
// itself refuses to hand over a display/window/context (there is no
// assertion to record in those cases - there is nothing to assert
// ABOUT). A destructor runs on ANY scope exit, so binding the print to
// one guarantees it fires exactly once, whatever path got there. A
// print sitting at the bottom of main() never ran on the paths that
// reproved (measured).
struct scope_reporter {
    ~scope_reporter() noexcept {
        checked_fprintf(stdout, "loop_parity_test: assercoes %d de %d avaliadas\n",
                        g_assertions_evaluated, k_planned_assertions);
    }
};

[[nodiscard]] std::string to_text(long long value) { return std::to_string(value); }

[[nodiscard]] std::string err_text(const glintfx::gltfx_err &err) {
    return std::string(glintfx::gltfx_err_code_name(err.code())) + "/" +
           std::string(err.rejected_value());
}

// ---------------------------------------------------------------
// The consumer object the loop calls back into. Inherits gltfx_loop_
// context_mark (LOOP-CONTEXT-MARK, S1d): costs exactly zero bytes and
// zero instructions in Release, and in the `debug`/`windows-debug`
// jobs makes the .so/.dll's own bind thunks check, before every single
// call, that this object is still alive. It gets NO assertion of its
// own here on purpose - a dead object at this call site would be a
// defect of THIS TEST, never of the library.
// ---------------------------------------------------------------
int g_app_destructions = 0;
int g_last_destroyed_id = 0;
int g_ticks_of_last_app = 0;
int g_destructions_seen_inside_callback = -1;

struct app : glintfx::gltfx_loop_context_mark {
    int id = 0;
    int ticks = 0;
    int stop_every = 5;
    int renders = 0;

    ~app() {
        ++g_app_destructions;
        g_last_destroyed_id = id;
    }

    app() noexcept = default;
    app(const app &) = delete;
    app &operator=(const app &) = delete;
    app(app &&) = delete;
    app &operator=(app &&) = delete;

    // P11/P12's own "the destructor runs AFTER the last callback"
    // half is measured HERE, from inside the callback itself: a
    // library that destroyed the context before or during this call
    // would leave a non-zero count behind in the global below.
    [[nodiscard]] bool frame(const glintfx::gltfx_frame_tick & /*tick*/) noexcept {
        ++ticks;
        g_ticks_of_last_app = ticks;
        g_destructions_seen_inside_callback = g_app_destructions;
        return (ticks % stop_every) != 0;
    }

    // PRESENT-EMPTY-FRAME (D-W8-56): run() calls this and then presents, so the draw lives HERE -
    // every present() that run() makes follows a draw, like the manual ones in main().
    void render(const glintfx::gltfx_frame_tick & /*tick*/) noexcept {
        draw_clear_frame();
        ++renders;
    }
};

} // namespace

// MOVED-STATE-TESTES (loop.hpp): opens its own display, window, context and loop, so it can run
// alone (a probe of the container links this same file). The moved-from husk is read with is_open()
// and destroyed while the moved-to loop is still alive, and the moved-to loop keeps ticking. The
// header promises the husk's destructor and forbids step/present/run on it; is_open() on the husk
// is read, not asserted, because no value is promised. Two checks, both through check().
static void loop_moved_from_destructor_is_safe() {
    glintfx::gltfx_rslt<glintfx::gltfx_display> display_opened = glintfx::gltfx_display::open();
    if (display_opened.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: MOVED-LOOP display open failed: %s\n",
                        err_text(display_opened.err()).c_str());
        return;
    }
    glintfx::gltfx_display display = std::move(display_opened.value());
    const glintfx::gltfx_window_desc desc{
        .title = "casca do laco",
        .application_id = "org.glintfx.loop_parity_test",
        .logical_size = {.width = 320, .height = 240},
    };
    glintfx::gltfx_rslt<glintfx::gltfx_window> window_opened =
        glintfx::gltfx_window::open(display, desc);
    if (window_opened.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: MOVED-LOOP window open failed: %s\n",
                        err_text(window_opened.err()).c_str());
        return;
    }
    glintfx::gltfx_window window = std::move(window_opened.value());
    glintfx::gltfx_rslt<glintfx::gltfx_gl_context> context_opened =
        glintfx::gltfx_gl_context::open(window, glintfx::gltfx_gl_context_desc{});
    if (context_opened.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: MOVED-LOOP context open failed: %s\n",
                        err_text(context_opened.err()).c_str());
        return;
    }
    glintfx::gltfx_gl_context context = std::move(context_opened.value());
    if (const glintfx::gltfx_rslt<void> current = context.make_current(); current.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: MOVED-LOOP make_current failed: %s\n",
                        err_text(current.err()).c_str());
        return;
    }
    glintfx::gltfx_rslt<glintfx::gltfx_loop> loop_opened =
        glintfx::gltfx_loop::open(display, window, context);
    if (loop_opened.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: MOVED-LOOP open failed: %s\n",
                        err_text(loop_opened.err()).c_str());
        return;
    }
    glintfx::gltfx_loop loop = std::move(loop_opened.value());

    std::optional<glintfx::gltfx_loop> first_holder;
    first_holder.emplace(std::move(loop));
    std::optional<glintfx::gltfx_loop> second_holder;
    second_holder.emplace(std::move(*first_holder));
    static_cast<void>(first_holder->is_open()); // read the husk; no value is promised
    first_holder.reset(); // the husk's destructor runs here, while second_holder is alive
    check("MOVED-LOOP-IS-OPEN", second_holder->is_open(), "MS-1 do laco movido",
          second_holder->is_open() ? "sim" : "nao");
    const bool moved_loop_ticks = second_holder->step().has_value();
    check("MOVED-LOOP-STEP", moved_loop_ticks,
          "MS-2 do laco movido, tique depois da morte da casca", moved_loop_ticks ? "sim" : "nao");
}

static int run_loop_parity() {
    // Unbuffer stdout explicitly - same fix, same reason, applied to
    // every fixture of this family (window_parity_test.cpp's own
    // header comment on this exact line: `_IOLBF` with size 0 crashed
    // the Windows CI job with 0xC0000409, `_IONBF` is the one mode
    // MSVC's own docs confirm actually disables buffering on Win32).
    checked_setvbuf(stdout, nullptr, _IONBF, 0);
    const scope_reporter reporter;

    glintfx::gltfx_rslt<glintfx::gltfx_display> display_opened = glintfx::gltfx_display::open();
    if (display_opened.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: gltfx_display::open() failed: %s\n",
                        err_text(display_opened.err()).c_str());
        return EXIT_FAILURE;
    }
    glintfx::gltfx_display display = std::move(display_opened.value());

    const glintfx::gltfx_window_desc desc{
        .title = "janela de paridade do laco principal",
        .application_id = "org.glintfx.loop_parity_test",
        .logical_size = {.width = 640, .height = 480},
    };
    glintfx::gltfx_rslt<glintfx::gltfx_window> window_opened =
        glintfx::gltfx_window::open(display, desc);
    if (window_opened.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: gltfx_window::open() failed: %s\n",
                        err_text(window_opened.err()).c_str());
        return EXIT_FAILURE;
    }
    glintfx::gltfx_window window = std::move(window_opened.value());

    // ===============================================================
    // P10, LIVE (D-091305): open() refuses BY NAME a graphics context
    // that is not open.
    //
    // THE TECHNIQUE, AND WHY IT IS THE ONLY ONE AVAILABLE (measured
    // refutation, 13/09/2026, registered in DECISOES_AUTONOMAS.md):
    // there is no seam anywhere in this tree that fabricates a
    // "closed" handle without a REAL open() against the backend first
    // - all three types are move-only, have no default constructor,
    // and their private constructor's only friend merely READS the
    // inner pointer of an already existing instance. What DOES work,
    // and is used here: open a real context, MOVE it into a second
    // handle, and hand the moved-from husk to gltfx_loop::open(). The
    // moved-from object's own m_impl is nulled by the move constructor
    // (src/platform/gl/gl_context_facade.cpp), so is_open() is false
    // while the real backend context is still perfectly alive inside
    // the destination handle - no backend teardown needed, and none of
    // the surrounding state disturbed.
    //
    // WHY THIS RUNS FIRST, BEFORE THE LOOP'S OWN CONTEXT EXISTS: the
    // pair below opens and closes a context of its own on this window;
    // doing that AFTER the loop's context is current would hand
    // `make_current` to a second context behind the loop's back. The
    // reopen is legitimate (gl_context_parity_test.cpp proves reopening
    // a window with the SAME - empty - option list is accepted, since
    // an empty list resolves to exactly the defaults the first open
    // already fixed).
    //
    // "display" AND "window" ARE PROVEN HERE TOO, WITH THE SAME HUSK
    // TECHNIQUE: each handle is moved out, open() is called, and the
    // handle is moved straight back, before any check() runs. Every
    // cell passes probe_context (a husk) as the third argument, so a
    // reordered or removed check falls through to the name "context"
    // and fails by name instead of crashing on a null impl. No early
    // return sits between a move out and its move back, so no
    // destructor ever runs on a live handle. The display/window
    // handles are restored before the rest of this file runs.
    //
    // RED PROOF (27/12/2026, run on the CI server only): three throwaway
    // mutants of refuse_if_closed() (no window check, no display check,
    // window checked before display) each made the matching cell above
    // fail. Runs and received values: docs/reviews/prova-vermelha-laco.md.
    // ===============================================================
    {
        const glintfx::gltfx_gl_context_desc probe_desc{};
        glintfx::gltfx_rslt<glintfx::gltfx_gl_context> probe_opened =
            glintfx::gltfx_gl_context::open(window, probe_desc);
        if (probe_opened.has_error()) {
            checked_fprintf(stderr, "loop_parity_test: contexto da sonda P10 falhou ao abrir: %s\n",
                            err_text(probe_opened.err()).c_str());
            return EXIT_FAILURE;
        }
        glintfx::gltfx_gl_context probe_context = std::move(probe_opened.value());
        const glintfx::gltfx_gl_context alive_context = std::move(probe_context);

        const glintfx::gltfx_rslt<glintfx::gltfx_loop> refused =
            glintfx::gltfx_loop::open(display, window, probe_context);
        const bool refused_by_name =
            refused.has_error() &&
            refused.err().code() == glintfx::gltfx_err_code::invalid_argument &&
            refused.err().rejected_value() == std::string_view{"context"};
        check("recusa_open_contexto_fechado", refused_by_name, "invalid_argument/context",
              refused.has_error() ? err_text(refused.err()) : std::string("aceito (sem erro)"));

        // Cell (a): window moved out, display still open -> "window".
        glintfx::gltfx_window window_held = std::move(window);
        const glintfx::gltfx_rslt<glintfx::gltfx_loop> refused_window =
            glintfx::gltfx_loop::open(display, window, probe_context);
        window = std::move(window_held);

        // Cell (b): display moved out, window open -> "display".
        glintfx::gltfx_display display_held = std::move(display);
        const glintfx::gltfx_rslt<glintfx::gltfx_loop> refused_display =
            glintfx::gltfx_loop::open(display, window, probe_context);

        // Cell (c): display AND window moved out -> "display", which
        // proves display is checked before window.
        glintfx::gltfx_window window_held_both = std::move(window);
        const glintfx::gltfx_rslt<glintfx::gltfx_loop> refused_both =
            glintfx::gltfx_loop::open(display, window, probe_context);
        window = std::move(window_held_both);
        display = std::move(display_held);

        if (!display.is_open() || !window.is_open()) {
            checked_fprintf(stderr, "loop_parity_test: restauracao das alcas P10 falhou\n");
            return EXIT_FAILURE;
        }

        const bool window_refused_by_name =
            refused_window.has_error() &&
            refused_window.err().code() == glintfx::gltfx_err_code::invalid_argument &&
            refused_window.err().rejected_value() == std::string_view{"window"};
        check("recusa_open_janela_fechada", window_refused_by_name, "invalid_argument/window",
              refused_window.has_error() ? err_text(refused_window.err())
                                         : std::string("aceito (sem erro)"));

        const bool display_refused_by_name =
            refused_display.has_error() &&
            refused_display.err().code() == glintfx::gltfx_err_code::invalid_argument &&
            refused_display.err().rejected_value() == std::string_view{"display"};
        check("recusa_open_display_fechado", display_refused_by_name, "invalid_argument/display",
              refused_display.has_error() ? err_text(refused_display.err())
                                          : std::string("aceito (sem erro)"));

        const bool both_refused_by_display =
            refused_both.has_error() &&
            refused_both.err().code() == glintfx::gltfx_err_code::invalid_argument &&
            refused_both.err().rejected_value() == std::string_view{"display"};
        check("recusa_open_display_antes_de_janela", both_refused_by_display,
              "invalid_argument/display com display e janela fechados",
              refused_both.has_error() ? err_text(refused_both.err())
                                       : std::string("aceito (sem erro)"));
    }

    const glintfx::gltfx_gl_context_desc empty_desc{};
    glintfx::gltfx_rslt<glintfx::gltfx_gl_context> context_opened =
        glintfx::gltfx_gl_context::open(window, empty_desc);
    if (context_opened.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: gltfx_gl_context::open() failed: %s\n",
                        err_text(context_opened.err()).c_str());
        return EXIT_FAILURE;
    }
    glintfx::gltfx_gl_context context = std::move(context_opened.value());
    if (const glintfx::gltfx_rslt<void> current = context.make_current(); current.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: make_current() failed: %s\n",
                        err_text(current.err()).c_str());
        return EXIT_FAILURE;
    }

    void *clear_color_addr = context.proc_address("glClearColor");
    void *clear_addr = context.proc_address("glClear");
    if (clear_color_addr == nullptr || clear_addr == nullptr) {
        checked_fprintf(stderr,
                        "loop_parity_test: proc_address falhou - glClearColor=%d glClear=%d\n",
                        clear_color_addr != nullptr, clear_addr != nullptr);
        return EXIT_FAILURE;
    }
    // NOLINTBEGIN(cppcoreguidelines-pro-type-reinterpret-cast) reason: the universal dlsym-style
    // function-to-object-pointer cast every GL loader already relies on (gl_context_parity_test.cpp
    // carries the same pair of markers, for the same two lines).
    g_clear_color = reinterpret_cast<gl_clear_color_fn>(clear_color_addr);
    g_clear = reinterpret_cast<gl_clear_fn>(clear_addr);
    // NOLINTEND(cppcoreguidelines-pro-type-reinterpret-cast) reason: closes the block above

    glintfx::gltfx_rslt<glintfx::gltfx_loop> loop_opened =
        glintfx::gltfx_loop::open(display, window, context);
    if (loop_opened.has_error()) {
        checked_fprintf(stderr, "loop_parity_test: gltfx_loop::open() failed: %s\n",
                        err_text(loop_opened.err()).c_str());
        return EXIT_FAILURE;
    }
    glintfx::gltfx_loop loop = std::move(loop_opened.value());

    // LOOP-FIRST-TICK-ELAPSED (13/09/2026): simulates the consumer's
    // own loading time between gltfx_loop::open() and the first
    // step() - 400 ms is bigger than k_gltfx_max_frame_elapsed
    // (250 ms) plus any scheduler jitter this container could plausibly
    // add, so the vermelho this proves (elapsed clamped to the ceiling
    // instead of P5's promised zero) is large and deterministic, never
    // "some small nonzero number that could be clock noise". sleep_for
    // never wakes EARLY, only late - oversleeping only widens this
    // margin, it can't shrink it. Same technique tests/container/
    // fatal_error_smoke.cpp's own line already uses in this same
    // fixture family.
    std::this_thread::sleep_for(std::chrono::milliseconds(400));

    // ===============================================================
    // Thirty manual step()/present() cycles: P2, P5, the monotonic
    // clock, and the two implications of P4 (called P-a and P-b in
    // sec. S4.4), all accumulated into booleans and asserted ONCE
    // after the loop - never one check() per tick, which would make
    // the printed assertion count depend on how many ticks ran.
    // ===============================================================
    constexpr int k_manual_ticks = 30;
    bool frame_index_contiguous = true;
    bool elapsed_within_contract = true;
    bool first_elapsed_zero = false;
    std::int64_t first_elapsed_ns = -1;  // LOOP-FIRST-TICK-ELAPSED: the observable prints the
                                         // NUMBER, never just "diferente de 0" (sec. S4.4).
    std::int64_t second_elapsed_ns = -1; // the tick right after the first - proves the
                                         // first-tick rule does not leak past it.
    bool now_never_went_back = true;
    bool p_a_holds = true;
    bool p_b_holds = true;
    bool swap_failure_seen = false;
    int rendered_frames = 0;
    std::int64_t total_step_ns = 0;
    std::int64_t max_step_ns = 0;
    std::uint64_t expected_index = 1;
    glintfx::gltfx_time_point previous_now{};
    bool have_previous_now = false;
    bool set_title_ok = true;
    // DIAGNOSTICO, nunca assercao: quantos dos 30 tiques o executor
    // recusou desenhar, e quantas trocas ele respondeu `skipped_hidden`.
    // Sem estes dois numeros, um `rendered_frames` baixo nao distingue
    // "o laco nao desenha" de "este executor nunca mostra a janela".
    int ticks_without_render = 0;
    int skipped_hidden_outcomes = 0;

    for (int i = 0; i < k_manual_ticks; ++i) {
        const auto step_start = std::chrono::steady_clock::now();
        glintfx::gltfx_rslt<glintfx::gltfx_frame_tick> ticked = loop.step();
        const auto step_end = std::chrono::steady_clock::now();
        if (ticked.has_error()) {
            checked_fprintf(stderr, "loop_parity_test: step() #%d falhou: %s\n", i + 1,
                            err_text(ticked.err()).c_str());
            return EXIT_FAILURE;
        }
        const glintfx::gltfx_frame_tick tick = ticked.value();

        const std::int64_t step_ns =
            std::chrono::duration_cast<std::chrono::nanoseconds>(step_end - step_start).count();
        total_step_ns += step_ns;
        if (step_ns > max_step_ns) {
            max_step_ns = step_ns;
        }

        if (tick.frame_index != expected_index) {
            frame_index_contiguous = false;
        }
        ++expected_index;

        if (tick.elapsed.nanoseconds < 0 ||
            tick.elapsed.nanoseconds > glintfx::k_gltfx_max_frame_elapsed.nanoseconds) {
            elapsed_within_contract = false;
        }
        if (i == 0) {
            first_elapsed_zero = tick.elapsed.nanoseconds == 0;
            first_elapsed_ns = tick.elapsed.nanoseconds;
            // LOOP-FIRST-TICK-ELAPSED, L-43 global ("testar sempre um
            // passo alem da fronteira recem-alargada"): a real gap
            // between tick 1 and tick 2, so a conserto that zeroed
            // EVERY tick (or reset frame_index every step) would be
            // caught by elapsed_do_segundo_tique_mede_de_verdade below
            // - this check is a veto against a super-conserto, and it
            // already passes today (the second tick already measures
            // for real); only the gemeo sem SO (loop_engine_test.cpp's
            // own second_step_measures_the_real_gap_from_the_first)
            // proves it bites, by mutation.
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        } else if (i == 1) {
            second_elapsed_ns = tick.elapsed.nanoseconds;
        }

        if (have_previous_now && tick.now.ticks < previous_now.ticks) {
            now_never_went_back = false;
        }
        previous_now = tick.now;
        have_previous_now = true;

        // P-b: a tick that refuses to render can only do so because the
        // last present() skipped a hidden window.
        if (!tick.should_render &&
            tick.last_present != glintfx::gltfx_present_outcome::skipped_hidden) {
            p_b_holds = false;
        }

        // P3's observable half, as far as the public API allows: the
        // window stays usable in the middle of a running loop. See this
        // file's own header comment for why this is NOT an assertion
        // about the ORDER inside step().
        if (i == k_manual_ticks / 2) {
            if (const glintfx::gltfx_rslt<void> titled = window.set_title("laco em execucao");
                titled.has_error()) {
                set_title_ok = false;
            }
        }

        if (!tick.should_render) {
            ++ticks_without_render;
        }
        if (tick.should_render) {
            draw_clear_frame();
            glintfx::gltfx_rslt<glintfx::gltfx_present_outcome> presented = loop.present();
            if (presented.has_error()) {
                swap_failure_seen = true;
                checked_fprintf(stderr,
                                "loop_parity_test: present() #%d falhou: %s (os_error_code=%lld)\n",
                                i + 1, err_text(presented.err()).c_str(),
                                static_cast<long long>(presented.err().os_error_code()));
                continue;
            }
            if (presented.value() == glintfx::gltfx_present_outcome::presented) {
                ++rendered_frames;
            } else if (presented.value() == glintfx::gltfx_present_outcome::skipped_hidden) {
                ++skipped_hidden_outcomes;
            }
        }

        // P-a: whatever the present() above produced, a tick that DID
        // present has to have said should_render first. Evaluated
        // against the NEXT tick's own last_present in the next
        // iteration; here it is the direct reading of this tick.
        if (tick.last_present == glintfx::gltfx_present_outcome::presented && !tick.should_render) {
            p_a_holds = false;
        }
    }

    checked_fprintf(stdout,
                    "loop_parity_test: diagnostico: tiques_sem_desenho=%d de %d, "
                    "trocas_respondidas_skipped_hidden=%d\n",
                    ticks_without_render, k_manual_ticks, skipped_hidden_outcomes);

    const std::int64_t mean_step_ns = total_step_ns / k_manual_ticks;
    checked_fprintf(stdout, "MEASURED loop_parity_test.mean_step_ns=%lld\n",
                    static_cast<long long>(mean_step_ns));
    checked_fprintf(stdout, "MEASURED loop_parity_test.max_step_ns=%lld\n",
                    static_cast<long long>(max_step_ns));
    checked_fprintf(stdout, "MEASURED loop_parity_test.rendered_frames=%d\n", rendered_frames);

    check("frame_index_contiguo", frame_index_contiguous, "1..30 sem lacuna",
          frame_index_contiguous ? std::string("contiguo")
                                 : std::string("lacuna detectada (ver stderr)"));
    check("elapsed_dentro_do_contrato", elapsed_within_contract, "0 <= elapsed <= 250 ms",
          elapsed_within_contract ? std::string("dentro") : std::string("fora"));
    check("elapsed_zero_no_primeiro_tique", first_elapsed_zero, "== 0", to_text(first_elapsed_ns));
    const bool elapsed_second_tick_measures_for_real =
        second_elapsed_ns >= 20'000'000 &&
        second_elapsed_ns <= glintfx::k_gltfx_max_frame_elapsed.nanoseconds;
    check("elapsed_do_segundo_tique_mede_de_verdade", elapsed_second_tick_measures_for_real,
          ">= 20ms e <= 250ms", to_text(second_elapsed_ns));
    check("now_nao_decrescente", now_never_went_back, "monotonico entre tiques",
          now_never_went_back ? std::string("monotonico") : std::string("andou para tras"));
    check("P_a_presented_implica_should_render", p_a_holds, "presented => should_render",
          p_a_holds ? std::string("vale") : std::string("violada"));
    check("P_b_sem_render_implica_skipped_hidden", p_b_holds,
          "!should_render => last_present == skipped_hidden",
          p_b_holds ? std::string("vale") : std::string("violada"));
    // D-W8-209: the floor is 27 of the 30 visible ticks, fixed before the first run with
    // WL-FRAME-ORDER: up to three callbacks may miss the 100 ms budget on a loaded runner.
    // ">= 1" let a loop that drew one frame and then froze pass from 13/09 to 09/10/2026.
    check("rendered_frames", rendered_frames >= 27, ">= 27 em 30 tiques visiveis",
          to_text(rendered_frames));
    check("set_title_no_meio_do_laco", set_title_ok, "ok()",
          set_title_ok ? std::string("ok") : std::string("erro"));

    // ===============================================================
    // P9, refusal half, through the FACADE (not through the pure atom
    // - the eight cells of validate_loop_callbacks() are already
    // proven on all five systems by loop_callbacks_validation_test;
    // repeating them here would count the same proof twice). ONE cell:
    // an empty on_frame, which proves the facade really does call the
    // atom before touching any port.
    // ===============================================================
    {
        const glintfx::gltfx_loop_callbacks empty_callbacks{};
        const glintfx::gltfx_rslt<void> refused = loop.run(empty_callbacks);
        const bool refused_by_name =
            refused.has_error() &&
            refused.err().code() == glintfx::gltfx_err_code::invalid_argument &&
            refused.err().rejected_value() == std::string_view{"on_frame"};
        check("recusa_run_on_frame_nulo", refused_by_name, "invalid_argument/on_frame",
              refused.has_error() ? err_text(refused.err()) : std::string("aceito (sem erro)"));
    }

    // ===============================================================
    // P9, termination half, through LAYER 3 (gltfx_bind_loop_callbacks,
    // S1c) crossing the REAL binary boundary: a member function pair
    // bound at compile time, an object that lives on this stack, and
    // on_frame returning false on the fifth tick.
    // ===============================================================
    {
        app bound_app;
        bound_app.id = 1;
        bound_app.stop_every = 5;
        const glintfx::gltfx_rslt<void> ran =
            loop.run(glintfx::gltfx_bind_loop_callbacks<&app::frame, &app::render>(bound_app));
        const bool five_ticks = !ran.has_error() && bound_app.ticks == 5;
        check("run_bind_encerra_em_5_tiques", five_ticks, "ok() com exatamente 5 tiques",
              ran.has_error() ? err_text(ran.err()) : to_text(bound_app.ticks) + " tique(s)");
    }

    // ===============================================================
    // P7, live: a frame-rate cap of 30 Hz with vsync OFF. The LOWER
    // bound is the one that proves the cap bites at all - without it,
    // thirty vsync-off frames cost under 700 ms (measured in fatia 5).
    // The UPPER bound only tolerates the 15.6 ms timer granularity a
    // Windows executor without a high-resolution timer carries.
    //
    // SAFETY VALVE [REV-3], fixed BEFORE this run and deliberately NOT
    // exercised here: should cap30_wall_ms exceed 1500 ON WINDOWS,
    // with Linux inside the band AND high_resolution_wait == 0 in the
    // same log, the UPPER bound rises ONCE, to the measured value plus
    // ten percent rounded up to a multiple of 100 ms, citing that run
    // in the commit that raises it. The LOWER bound never moves. No
    // number here has been raised: the band below is the one written
    // before any data existed.
    // ===============================================================
    {
        if (const glintfx::gltfx_rslt<void> off =
                context.set_option({.id = glintfx::gltfx_gfx_option::vsync, .value = 0});
            off.has_error()) {
            checked_fprintf(stderr, "loop_parity_test: set_option(vsync=off) falhou: %s\n",
                            err_text(off.err()).c_str());
            return EXIT_FAILURE;
        }
        if (const glintfx::gltfx_rslt<void> capped =
                context.set_option({.id = glintfx::gltfx_gfx_option::frame_rate_cap, .value = 30});
            capped.has_error()) {
            checked_fprintf(stderr, "loop_parity_test: set_option(frame_rate_cap=30) falhou: %s\n",
                            err_text(capped.err()).c_str());
            return EXIT_FAILURE;
        }

        // LEITURA DE VOLTA DA OPCAO (plano espera-win32.md sec. 5.2
        // item 1, achado H2-A): separa "o motor nao esperou porque
        // frame_rate_cap_hz() nunca chegou a 30" de qualquer outra
        // hipotese. O teste ja reprova se set_option() falhar (acima);
        // esta linha reprova TAMBEM se ele gravar e nao ler de volta o
        // mesmo valor - a mesma classe de defeito que este arquivo's
        // own header comment ja descreve para set_option()/present().
        const glintfx::gltfx_rslt<std::int64_t> cap_read_back =
            context.option(glintfx::gltfx_gfx_option::frame_rate_cap);
        const std::int64_t cap30_opcao_lida =
            cap_read_back.has_value() ? cap_read_back.value() : -1;
        checked_fprintf(stdout, "MEASURED loop_parity_test.cap30_opcao_lida=%lld\n",
                        static_cast<long long>(cap30_opcao_lida));
        check("cap30_opcao_lida", !cap_read_back.has_error() && cap30_opcao_lida == 30, "== 30",
              cap_read_back.has_error() ? err_text(cap_read_back.err())
                                        : to_text(cap30_opcao_lida));

        // UM numero so para este trecho, lido pelo laco E pelo portao
        // logo abaixo: se alguem mudar a quantidade de ciclos e o
        // portao continuar comparando com um literal antigo, a
        // comparacao passa a ser sempre falsa em silencio - a familia
        // exata de defeito que esta fatia existe para cacar.
        constexpr int k_cap_ticks = 30;
        int cap_ticks_without_render = 0;
        // INSTRUMENTACAO POR TIQUE (plano sec. 5.2 item 2): separa "o
        // motor nao esperou" de "esperou pouco" - nunca asseverada
        // igual entre sistemas (tests/measured_exceptions.txt carrega a
        // linha), so' impressa. Com o teto vivo o minimo de 29 dos 30
        // tiques e' >= ~20 ms; se sair em microssegundos, o motor nao
        // chegou a esperar (F9/F10 do plano).
        std::int64_t cap_step_ns_min = -1;
        std::int64_t cap_step_ns_max = -1;
        std::int64_t cap_step_ns_total = 0;
        const auto cap_start = std::chrono::steady_clock::now();
        for (int i = 0; i < k_cap_ticks; ++i) {
            const auto cap_step_start = std::chrono::steady_clock::now();
            glintfx::gltfx_rslt<glintfx::gltfx_frame_tick> ticked = loop.step();
            const auto cap_step_end = std::chrono::steady_clock::now();
            if (ticked.has_error()) {
                checked_fprintf(stderr, "loop_parity_test: step() com teto #%d falhou: %s\n", i + 1,
                                err_text(ticked.err()).c_str());
                return EXIT_FAILURE;
            }
            const std::int64_t cap_step_ns =
                std::chrono::duration_cast<std::chrono::nanoseconds>(cap_step_end - cap_step_start)
                    .count();
            cap_step_ns_total += cap_step_ns;
            if (cap_step_ns_min < 0 || cap_step_ns < cap_step_ns_min) {
                cap_step_ns_min = cap_step_ns;
            }
            if (cap_step_ns > cap_step_ns_max) {
                cap_step_ns_max = cap_step_ns;
            }
            if (!ticked.value().should_render) {
                ++cap_ticks_without_render;
                continue;
            }
            draw_clear_frame();
            const glintfx::gltfx_rslt<glintfx::gltfx_present_outcome> presented = loop.present();
            if (presented.has_error()) {
                swap_failure_seen = true;
                checked_fprintf(stderr, "loop_parity_test: present() com teto #%d falhou: %s\n",
                                i + 1, err_text(presented.err()).c_str());
                continue;
            }
        }
        const auto cap_end = std::chrono::steady_clock::now();
        const std::int64_t cap30_wall_ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(cap_end - cap_start).count();
        checked_fprintf(stdout, "MEASURED loop_parity_test.cap30_wall_ms=%lld\n",
                        static_cast<long long>(cap30_wall_ms));
        const std::int64_t cap_step_ns_mean = cap_step_ns_total / k_cap_ticks;
        checked_fprintf(stdout, "MEASURED loop_parity_test.cap30_step_ns_min=%lld\n",
                        static_cast<long long>(cap_step_ns_min));
        checked_fprintf(stdout, "MEASURED loop_parity_test.cap30_step_ns_mean=%lld\n",
                        static_cast<long long>(cap_step_ns_mean));
        checked_fprintf(stdout, "MEASURED loop_parity_test.cap30_step_ns_max=%lld\n",
                        static_cast<long long>(cap_step_ns_max));
        // DIAGNOSTICO, nunca assercao: um tique que recusa desenhar paga
        // a espera de janela escondida (100 ms) EM VEZ da espera do teto
        // de quadros, entao este numero e' o que separa "o teto nao
        // morde" de "este executor reporta a janela como escondida".
        checked_fprintf(stdout,
                        "loop_parity_test: diagnostico: cap30_tiques_sem_desenho=%d de %d\n",
                        cap_ticks_without_render, k_cap_ticks);
        // CONDICIONADA, no mesmo molde de hidden_detected/restored do
        // fixture irmao (loop_hidden_test): a chave sai impressa SEMPRE,
        // e a faixa so deixa de reprovar quando o diagnostico irmao
        // prova que o executor nao deixou o laco desenhar em NENHUM dos
        // 30 tiques. Nesse estado cada tique paga a espera de janela
        // oculta (100 ms) em vez da espera do teto, e o numero medido
        // nao fala mais sobre o teto. Medido no container de 13/09 a
        // 09/10/2026 e atribuido ao kwin_wayland --virtual, mas era
        // defeito nosso: a biblioteca pedia o retorno de quadro DEPOIS do
        // commit do eglSwapBuffers (WL-FRAME-ORDER, D-W8-208). Desde o
        // conserto o container desenha os 30 tiques e a faixa reprova
        // nele tambem. A valvula fica para o executor que de fato
        // esconda a janela (item SONDA-OCULTA-PUNE-JANELA-VISIVEL, TODO.md,
        // decisao do lider), com a prova da biblioteca no lugar dele
        // (frame_cap_schedule_test, sem sistema operacional, seis celulas
        // que mordem por mutacao).
        //
        // TODOS os tiques, nunca "ao menos um" (achado da re-verificacao
        // por arquivo:linha, 13/09/2026): a primeira versao desta linha
        // desligava a faixa assim que UM tique de 30 recusasse desenhar,
        // e o comentario acima ja dizia "nenhum dos 30" - o texto estava
        // certo e o codigo nao o alcancava. O estrago seria calado e
        // grande: cada tique sem desenho troca a espera do teto pela
        // espera de janela oculta (100 ms), entao UM tique perdido nao
        // tira a rodada da faixa - so o trecho INTEIRO tira. Com a
        // versao antiga, um executor que pulasse um unico quadro faria
        // a verificacao do teto desaparecer sem que nada no log
        // dissesse isso.
        const bool cap_every_tick_was_hidden = cap_ticks_without_render == k_cap_ticks;
        check("cap30_wall_ms",
              cap_every_tick_was_hidden || (cap30_wall_ms >= 900 && cap30_wall_ms <= 1500),
              "900..1500 ms, desligado SO quando os 30 tiques recusaram desenhar "
              "(SONDA-OCULTA-PUNE-JANELA-VISIVEL)",
              to_text(cap30_wall_ms) + " ms, com " + to_text(cap_ticks_without_render) + " de " +
                  to_text(k_cap_ticks) + " tiques sem desenho");

        // The cap is left OFF for everything below: the ownership cells
        // that follow count destructors, never milliseconds, and a
        // 30 Hz cap would make each of them cost a real second.
        if (const glintfx::gltfx_rslt<void> uncapped =
                context.set_option({.id = glintfx::gltfx_gfx_option::frame_rate_cap, .value = 0});
            uncapped.has_error()) {
            checked_fprintf(stderr, "loop_parity_test: set_option(frame_rate_cap=0) falhou: %s\n",
                            err_text(uncapped.err()).c_str());
            return EXIT_FAILURE;
        }
    }

    // ===============================================================
    // GFX-PRESET, P4 cell (4) (docs/auditoria-api-gfx-preset.md, D-A68): the 30 fps cap that
    // `preset = power_saving` hands over is OBEYED by the loop - measured by the cadence of real
    // ticks, the same technique and the same band as P7 above, never only by reading the option
    // back. The cap comes from the preset (the row of the table), not from a hand-set
    // frame_rate_cap; vsync is turned off by hand afterwards because the preset turns it on and the
    // band only proves the cap when vsync does not pace the frame (the label stays the consumer's,
    // gl_context_parity_test.cpp proves that cell). The SAME SONDA-OCULTA-PUNE-JANELA-VISIVEL
    // exemption applies, for the same measured reason: in the Linux container every tick may be
    // refused as hidden, and there the cadence proves nothing - the read-back check below is the
    // one that bites in that executor.
    // ===============================================================
    {
        if (const glintfx::gltfx_rslt<void> applied =
                context.set_option({.id = glintfx::gltfx_gfx_option::preset,
                                    .value = glintfx::k_gltfx_preset_power_saving});
            applied.has_error()) {
            checked_fprintf(stderr,
                            "loop_parity_test: set_option(preset=power_saving) falhou: %s\n",
                            err_text(applied.err()).c_str());
            return EXIT_FAILURE;
        }
        if (const glintfx::gltfx_rslt<void> off =
                context.set_option({.id = glintfx::gltfx_gfx_option::vsync, .value = 0});
            off.has_error()) {
            checked_fprintf(stderr,
                            "loop_parity_test: set_option(vsync=off) apos o preset falhou: %s\n",
                            err_text(off.err()).c_str());
            return EXIT_FAILURE;
        }
        const glintfx::gltfx_rslt<std::int64_t> preset_cap_read =
            context.option(glintfx::gltfx_gfx_option::frame_rate_cap);
        const std::int64_t preset_cap30_opcao_lida =
            preset_cap_read.has_value() ? preset_cap_read.value() : -1;
        check("preset_cap30_opcao_lida",
              !preset_cap_read.has_error() && preset_cap30_opcao_lida == 30,
              "== 30, vindo de preset=power_saving",
              preset_cap_read.has_error() ? err_text(preset_cap_read.err())
                                          : to_text(preset_cap30_opcao_lida));

        constexpr int k_preset_cap_ticks = 30;
        int preset_ticks_without_render = 0;
        const auto preset_cap_start = std::chrono::steady_clock::now();
        for (int i = 0; i < k_preset_cap_ticks; ++i) {
            glintfx::gltfx_rslt<glintfx::gltfx_frame_tick> ticked = loop.step();
            if (ticked.has_error()) {
                checked_fprintf(stderr,
                                "loop_parity_test: step() com teto do preset #%d falhou: %s\n",
                                i + 1, err_text(ticked.err()).c_str());
                return EXIT_FAILURE;
            }
            if (!ticked.value().should_render) {
                ++preset_ticks_without_render;
                continue;
            }
            draw_clear_frame();
            const glintfx::gltfx_rslt<glintfx::gltfx_present_outcome> presented = loop.present();
            if (presented.has_error()) {
                swap_failure_seen = true;
                checked_fprintf(stderr,
                                "loop_parity_test: present() com teto do preset #%d falhou: %s\n",
                                i + 1, err_text(presented.err()).c_str());
                continue;
            }
        }
        const std::int64_t preset_cap30_wall_ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                  preset_cap_start)
                .count();
        checked_fprintf(stdout,
                        "loop_parity_test: diagnostico: preset_cap30_wall_ms=%lld, "
                        "preset_cap30_tiques_sem_desenho=%d de %d\n",
                        static_cast<long long>(preset_cap30_wall_ms), preset_ticks_without_render,
                        k_preset_cap_ticks);
        check("preset_cap30_wall_ms",
              preset_ticks_without_render == k_preset_cap_ticks ||
                  (preset_cap30_wall_ms >= 900 && preset_cap30_wall_ms <= 1500),
              "900..1500 ms, desligado SO quando os 30 tiques recusaram desenhar "
              "(SONDA-OCULTA-PUNE-JANELA-VISIVEL)",
              to_text(preset_cap30_wall_ms) + " ms, com " + to_text(preset_ticks_without_render) +
                  " de " + to_text(k_preset_cap_ticks) + " tiques sem desenho");

        // Back to the state the cells below expect: cap off (the label stays power_saving).
        if (const glintfx::gltfx_rslt<void> uncapped =
                context.set_option({.id = glintfx::gltfx_gfx_option::frame_rate_cap, .value = 0});
            uncapped.has_error()) {
            checked_fprintf(
                stderr, "loop_parity_test: set_option(frame_rate_cap=0) apos o preset falhou: %s\n",
                err_text(uncapped.err()).c_str());
            return EXIT_FAILURE;
        }
    }

    check("swap_buffers_sem_falha", !swap_failure_seen, "nenhuma falha de troca de quadro",
          swap_failure_seen ? std::string("houve") : std::string("nenhuma"));

    // ===============================================================
    // P11 - FORM 1 of context ownership: destroy_context set, handed
    // to run(callbacks). Destroyed EXACTLY ONCE, AFTER the last
    // callback, on every return path. Two cells (sec. S4.4).
    // ===============================================================
    {
        const int before = g_app_destructions;
        g_destructions_seen_inside_callback = -1;
        g_ticks_of_last_app = 0;
        app *owned = new app;
        owned->id = 11;
        owned->stop_every = 3;
        const glintfx::gltfx_rslt<void> ran =
            loop.run(glintfx::gltfx_adopt_loop_callbacks<&app::frame, &app::render>(owned));
        const int destroyed = g_app_destructions - before;
        const bool cell_ok = destroyed == 1 && g_destructions_seen_inside_callback == before &&
                             (!ran.has_error() && g_ticks_of_last_app == 3);
        check("posse_forma1_encerramento_no_3o_tique", cell_ok,
              "destrutor 1x, depois da ultima chamada de volta, com 3 tiques",
              to_text(destroyed) + " destruicao(oes), " + to_text(g_ticks_of_last_app) +
                  " tique(s), vistas dentro da chamada=" +
                  to_text(g_destructions_seen_inside_callback - before) +
                  (ran.has_error() ? (", run=" + err_text(ran.err())) : std::string(", run=ok")));
    }
    {
        const int before = g_app_destructions;
        g_ticks_of_last_app = 0;
        app *owned = new app;
        owned->id = 12;
        owned->stop_every = 1;
        const glintfx::gltfx_rslt<void> ran =
            loop.run(glintfx::gltfx_adopt_loop_callbacks<&app::frame, &app::render>(owned));
        const int destroyed = g_app_destructions - before;
        const bool cell_ok = destroyed == 1 && !ran.has_error() && g_ticks_of_last_app == 1;
        check("posse_forma1_caminho_curto_1_tique", cell_ok, "destrutor 1x no caminho curto",
              to_text(destroyed) + " destruicao(oes), " + to_text(g_ticks_of_last_app) +
                  " tique(s)");
    }

    // ===============================================================
    // P12 - FORM 2: a context handed to set_callbacks() survives any
    // number of run() calls and is destroyed exactly once, when
    // replaced or when the loop dies. Three cells (sec. S4.4).
    // ===============================================================
    {
        // (i) the SAME object across two run() calls: ten ticks, zero
        // destructions in between.
        const int before = g_app_destructions;
        app *stored = new app;
        stored->id = 21;
        stored->stop_every = 5;
        const glintfx::gltfx_rslt<void> set = loop.set_callbacks(
            glintfx::gltfx_adopt_loop_callbacks<&app::frame, &app::render>(stored));
        const glintfx::gltfx_rslt<void> first_run = set.has_error() ? set : loop.run();
        const glintfx::gltfx_rslt<void> second_run = first_run.has_error() ? first_run : loop.run();
        const int destroyed = g_app_destructions - before;
        const bool cell_ok = !second_run.has_error() && destroyed == 0 && g_ticks_of_last_app == 10;
        check("posse_forma2_mesmo_objeto_em_dois_run", cell_ok,
              "10 tiques no MESMO objeto, destrutor 0x",
              to_text(g_ticks_of_last_app) + " tique(s), " + to_text(destroyed) +
                  " destruicao(oes)" +
                  (second_run.has_error() ? (", run=" + err_text(second_run.err()))
                                          : std::string(", run=ok")));
    }
    {
        // (ii) a loop that owns a stored context and simply goes out of
        // scope: the destruction is the facade's own `delete m_impl`.
        const int before = g_app_destructions;
        bool opened_ok = false;
        {
            glintfx::gltfx_rslt<glintfx::gltfx_loop> scoped_opened =
                glintfx::gltfx_loop::open(display, window, context);
            if (!scoped_opened.has_error()) {
                opened_ok = true;
                glintfx::gltfx_loop scoped = std::move(scoped_opened.value());
                app *stored = new app;
                stored->id = 22;
                stored->stop_every = 5;
                const glintfx::gltfx_rslt<void> set = scoped.set_callbacks(
                    glintfx::gltfx_adopt_loop_callbacks<&app::frame, &app::render>(stored));
                if (set.has_error()) {
                    opened_ok = false;
                }
            }
        }
        const int destroyed = g_app_destructions - before;
        const bool cell_ok = opened_ok && destroyed == 1 && g_last_destroyed_id == 22;
        check("posse_forma2_destruido_ao_sair_de_escopo", cell_ok, "destrutor 1x ao sair do escopo",
              to_text(destroyed) + " destruicao(oes), ultimo id=" + to_text(g_last_destroyed_id));
    }
    {
        // (iii) move assignment between two open loops, each owning its
        // own stored context: the destination destroys ITS OWN before
        // taking the source's, and the moved-from source destroys
        // nothing when it dies.
        const int before = g_app_destructions;
        int destroyed_at_move = -1;
        int id_at_move = 0;
        bool setup_ok = false;
        {
            glintfx::gltfx_rslt<glintfx::gltfx_loop> a_opened =
                glintfx::gltfx_loop::open(display, window, context);
            glintfx::gltfx_rslt<glintfx::gltfx_loop> b_opened =
                glintfx::gltfx_loop::open(display, window, context);
            if (!a_opened.has_error() && !b_opened.has_error()) {
                glintfx::gltfx_loop a = std::move(a_opened.value());
                glintfx::gltfx_loop b = std::move(b_opened.value());
                app *a_app = new app;
                a_app->id = 31;
                app *b_app = new app;
                b_app->id = 32;
                const glintfx::gltfx_rslt<void> set_a = a.set_callbacks(
                    glintfx::gltfx_adopt_loop_callbacks<&app::frame, &app::render>(a_app));
                const glintfx::gltfx_rslt<void> set_b = b.set_callbacks(
                    glintfx::gltfx_adopt_loop_callbacks<&app::frame, &app::render>(b_app));
                setup_ok = !set_a.has_error() && !set_b.has_error();
                if (setup_ok) {
                    a = std::move(b);
                    destroyed_at_move = g_app_destructions - before;
                    id_at_move = g_last_destroyed_id;
                }
            }
        }
        const int destroyed_total = g_app_destructions - before;
        const bool cell_ok = setup_ok && destroyed_at_move == 1 && id_at_move == 31 &&
                             destroyed_total == 2 && g_last_destroyed_id == 32;
        check("posse_forma2_atribuicao_por_movimento", cell_ok,
              "1x no destino antes de receber, 0x no movido-de, 2x no total",
              to_text(destroyed_at_move) + " no movimento (id=" + to_text(id_at_move) + "), " +
                  to_text(destroyed_total) +
                  " no total (ultimo id=" + to_text(g_last_destroyed_id) + ")");
    }

    loop_moved_from_destructor_is_safe();

    if (g_assertions_evaluated != k_planned_assertions) {
        checked_fprintf(
            stderr,
            "loop_parity_test: FAIL - %d assercoes avaliadas, %d planejadas (GODS_LAWS.md "
            "GL-40: piso de varredura nao-vazia)\n",
            g_assertions_evaluated, k_planned_assertions);
        return EXIT_FAILURE;
    }
    if (g_assertions_failed > 0) {
        checked_fprintf(stderr, "loop_parity_test: FAIL - %d de %d assercoes reprovaram\n",
                        g_assertions_failed, g_assertions_evaluated);
        return EXIT_FAILURE;
    }

    // No explicit close() anywhere: loop, context, window and display
    // are destroyed in reverse order of creation by ordinary scope
    // exit (GODS_LAWS.md GL-22's own RAII shape, the same teardown
    // window_parity_test.cpp's own final comment already proves).
    return EXIT_SUCCESS;
}

int main() {
    try {
        return run_loop_parity();
    } catch (const std::exception &error) {
        checked_fprintf(stderr, "loop_parity_test: excecao fora do laco: %s\n", error.what());
        return EXIT_FAILURE;
    } catch (...) {
        checked_fprintf(stderr, "loop_parity_test: excecao desconhecida fora do laco\n");
        return EXIT_FAILURE;
    }
}
