// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

#include <glintfx/core/err.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/gl/gfx_option.hpp>
#include <glintfx/platform/gl/gpu.hpp>

#include "platform/gl/gpu_kind_state.hpp"
#include "platform/wayland/frame_callback_sequence.hpp"

// platform/wayland/egl_context_adapter.hpp - W-EGL (docs/plano-w6b-
// placa-e-laco.md fatia 3, D-W6b-1/4/5/6/7/17/18, GODS_LAWS.md GL-04/
// GL-07/GL-17/GL-19/GL-31): the ONE type that turns an already-open
// wayland_window_adapter's own wl_surface (window_adapter.hpp, WL-
// WINDOW fatia W-E) into a real, current-able OpenGL 3.3 core context -
// wayland_egl_context_adapter, checked against platform::gl_context_
// adapter_port by selected_gl_context_adapter_check.cpp, this SAME
// fatia. gl_context_facade.cpp (fatia 2b, already frozen) is the ONLY
// caller: it resolves the FULL options table BEFORE this adapter's own
// open() is ever called (D-W6b-25's own fixation-before-support
// ordering), so every gltfx_gfx_option_entry this class ever sees is
// already shape-checked.
//
// wl_surface/wl_egl_window/wl_callback FORWARD-DECLARED, <wayland-
// client.h>/<wayland-egl.h> NOT included here (the SAME reasoning
// window_adapter.hpp/display_adapter.hpp already document one file
// over): a pointer is all this header needs. EGLDisplay/EGLContext/
// EGLSurface are spelled `void *` rather than pulling in <EGL/egl.h> -
// Khronos's own <EGL/eglplatform.h> types all three as a bare `void *`
// typedef, so this is not a lossy simplification, only a header this
// internal type never needs to include (the real EGL calls live
// entirely in egl_context_adapter.cpp, where the real headers are).
struct wl_surface;
struct wl_egl_window;
struct wl_callback;
struct wl_display;

namespace glintfx::platform {

class wayland_window_adapter;

// The three DEDICATED atoms this adapter's own open() runs, in order
// (this file's own header comment names each step's failure mode -
// egl_context_adapter.cpp is where every one of these actually calls
// into EGL/libwayland-egl):
//
//   1. create_egl_display() - eglGetPlatformDisplay(EGL_PLATFORM_
//      WAYLAND_KHR, ...) over the wl_display this window's own
//      wl_surface already belongs to (window.native_display() - this
//      class never needs a separate wayland_display_adapter reference,
//      the SAME reason gl_context_facade.cpp's own open() call only
//      ever hands this adapter the window, docs/plano-w6b-placa-e-
//      laco.md fatia 3's own F2 fact), then eglInitialize()/
//      eglBindAPI(EGL_OPENGL_API).
//   2. choose_config() - reads `msaa_samples`/`srgb_framebuffer`
//      (open_only, gfx_option.hpp) from the already-resolved options
//      span open() receives; RGBA8+stencil8 always (D-W6b-4). A config
//      this driver cannot produce REFUSES naming the option that could
//      not be honored (gltfx_err_code::unsupported, D-W6b-16's "nunca
//      degrada em silencio") - never silently drops the request.
//   3. create_context() - EGL_CONTEXT_MAJOR/MINOR_VERSION 3/3,
//      EGL_CONTEXT_OPENGL_PROFILE_MASK core-only (D-W6b-4: "sem
//      forward-compatible"), then validate_gl_context_version() (gl_
//      version_policy.hpp, fatia 2b) against what the driver actually
//      granted - never trusting the REQUEST as proof of the RESULT.
//
// create_egl_window() is its OWN step, not folded into create_
// context(): wl_egl_window_create() needs the window's own pixel_
// size() (never logical_size() - the same D-W6a-17 distinction this
// header's own top comment already cites), which is unrelated to
// negotiating a GL version.
//
// egl_wire_present_ports::request_frame() (egl_present_wire.hpp,
// D-W8-F11) asks for the wl_surface.frame callback right before every
// eglSwapBuffers(), the first one included; frame_callback_sequence.hpp
// decides when the wait for it is armed.
//
// close() TEARS DOWN IN REVERSE ORDER (this fatia's own read of tests/
// container/egl_probe_smoke.cpp's own header comment, the fatia-1
// sonda this fatia's own briefing named as "o mapa do caminho que
// funciona, medido"): unbind+destroy the EGL context, destroy the EGL
// surface, give the EGL display back, THEN wl_egl_window_destroy()
// (GL-CTX-SHARED-EGLDISPLAY: the context is unbound only when it is the
// current one, and eglTerminate() runs only for the last user of the
// display, egl_display_use_count.hpp, because every context over one
// wl_display gets the same EGLDisplay)
// - egl_probe_smoke.cpp's own header comment documents the real SIGSEGV
// a reviewer found from getting this order wrong (eglTerminate() after
// the underlying wl_display connection was already gone). This class
// never owns that connection itself (window MUST outlive the context,
// context.hpp's own precondition) - the risk that comment describes
// does not apply HERE, but the teardown ORDER it establishes as EGL's
// own documented contract still does, and this class follows it.
class wayland_egl_context_adapter {
  public:
    wayland_egl_context_adapter() noexcept = default;

    // PINNED, NEVER MOVABLE (FACADE-PIN, docs/plano-conserto-fachadas-
    // uaf.md sec. 3/6/7.2, varredura #7) - a live adapter owns a real
    // EGL display/context/surface and a wl_egl_window, same reasoning
    // as before. Moving used to be allowed via std::exchange() on every
    // pointer, INCLUDING m_pending_frame_callback - safe ONLY because
    // egl_wire_present_ports::request_frame() (registers `this` with wl_callback_add_
    // listener) is called exclusively from swap_buffers(), always AFTER
    // gl_context_facade.cpp's own move into the heap, never from
    // open(). That safety was an accident of call order, not of
    // design (this plan's own D1: "a opcao B mantem exatamente essa
    // dependencia e a esconde melhor") - deleting the move closes the
    // class of defect by construction, uniform with every other adapter
    // in this fatia, so a future refactor that arms the frame callback
    // from open() cannot silently reintroduce the crash.
    wayland_egl_context_adapter(const wayland_egl_context_adapter &) = delete;
    wayland_egl_context_adapter &operator=(const wayland_egl_context_adapter &) = delete;
    wayland_egl_context_adapter(wayland_egl_context_adapter &&) = delete;
    wayland_egl_context_adapter &operator=(wayland_egl_context_adapter &&) = delete;

    ~wayland_egl_context_adapter();

    // DELIBERATELY NOT PART OF gl_context_adapter_port (src/platform/
    // port/gl_context_adapter_port.hpp's own header comment, "porta
    // gorda"/"open() exclu­ido"): the concrete parameter type is
    // Wayland-specific. `window` MUST already be open() (gl_context_
    // facade.cpp's own precondition, checked one layer up); `options`
    // is the FULLY RESOLVED table gl_context_facade.cpp's own
    // resolve_full_option_table() already produced - every row of
    // gfx_option_registry.hpp's own table, in id order, one entry
    // each, never a partial list this adapter has to fill defaults
    // into itself.
    [[nodiscard]] gltfx_rslt<void> open(wayland_window_adapter &window,
                                        std::span<const gltfx_gfx_option_entry> options) noexcept;

    // Idempotent-safe: destroys whatever this adapter still owns, in
    // the reverse order this file's own top comment names. Safe to
    // call on a moved-from or never-opened instance.
    void close() noexcept;

    [[nodiscard]] bool is_open() const noexcept { return m_egl_context != nullptr; }

    [[nodiscard]] gltfx_rslt<void> make_current() noexcept;

    // D-W6b-6's own contract (context.hpp's own header comment, item
    // 2): NEVER blocks indefinitely. Drives frame_callback_sequence.hpp
    // (this fatia) for the budgeted wait, and gl_surface_size_policy.hpp
    // (fatia 2b) to decide whether wl_egl_window_resize() is due before
    // this frame ever reaches eglSwapBuffers().
    [[nodiscard]] gltfx_rslt<gltfx_present_outcome> swap_buffers() noexcept;

    // present_would_skip() - LOOP-RUN fatia 7 (docs/plano-w6b-fatias-
    // 6-8.md, D-W6b-46, gl_context_adapter_port.hpp's own header
    // comment has the full contract): the sonda gltfx_loop's own
    // oculto-wait tick asks WITHOUT spending a real presentation.
    // Consults, in this order (the order the decision's own reasoning
    // names - the SYSTEM's own affirmative signal first, because it is
    // cheap and arrives before the alternative ever could; the aging
    // frame callback second, because a compositor that never affirms
    // `suspended` still stops calling back once it stops repainting
    // this surface, SDL #12156's own finding this decision's own
    // comment cites): m_window's own state().state(suspended) bit
    // (window_state.hpp, D-W6b-51 - read the SAME way resize_surface_
    // if_due() already reads this window's own pixel_size()), OR
    // m_frame_sequence.pending_older_than() against a fresh clock
    // reading. swap_buffers() below (the vsync=off branch, D-W6b-46)
    // calls through this SAME method rather than re-deriving either
    // half of the decision itself.
    [[nodiscard]] bool present_would_skip() const noexcept;

    [[nodiscard]] void *proc_address(std::string_view name) const noexcept;

    // Only ever called with a `live` entry (gl_context_facade.cpp's
    // own set_option() already refused an open_only/read_only entry
    // before reaching here, gfx_option_validation.hpp) - `vsync` is
    // the one id this adapter acts on directly (D-W6b-18): `adaptive`
    // has no Wayland/EGL equivalent (this fatia's own busca, docs/
    // plano-w6b-placa-e-laco.md sec. 0) and is refused BY NAME, never
    // silently downgraded to `on`. Every other live id (frame_rate_cap,
    // preset, and so on) is accepted here with no effect of its own:
    // gl_context_facade.cpp's own current_values stores whatever value a
    // consumer set, generically, for option() to read back, and the
    // layer that gives an id real behavior acts on it there - the loop
    // for frame_rate_cap, the facade for preset (it expands a preset
    // into its rows, and an `automatic` into the concrete suggestion,
    // before this adapter is ever asked).
    [[nodiscard]] gltfx_rslt<void> apply_option(gltfx_gfx_option_entry entry) noexcept;

    [[nodiscard]] gltfx_gfx_option_support option_support(gltfx_gfx_option id) const noexcept;

    // sec. 10.3's own "minimo honesto" (D-W6b-13): `name` is always
    // GL_RENDERER once a context is current; `kind` stays `unknown`
    // until fatia 5b's own drm_gpu_kind.hpp teaches this adapter how to
    // classify a REAL driver answer - this fatia never guesses.
    [[nodiscard]] gltfx_gpu_info gpu() const noexcept { return m_gpu.read(); }

    // FACADE-PIN (docs/plano-conserto-fachadas-uaf.md, T0): the fifth
    // pair tests/container/facade_pin_smoke.cpp's own T0 compares
    // against wl_proxy_get_user_data() - same "internal, never
    // installed" visibility every other adapter accessor in this
    // project already has, added ONLY so that fixture can read the
    // pending frame callback back after swap_buffers(); nothing inside
    // this class needs it exposed for its own sake. Null until the first
    // present requests a frame callback (egl_wire_present_ports::request_frame(), right
    // before eglSwapBuffers(), whether the swap then succeeds or not),
    // null again once the compositor answers it (frame_callback_done()),
    // and null when wl_surface_frame() could not allocate one.
    [[nodiscard]] wl_callback *pending_frame_callback() const noexcept {
        return m_pending_frame_callback;
    }

    // INBOX (drenagem 06/09/2026), same "internal, never installed"
    // visibility as pending_frame_callback() right above: whether
    // create_context()'s own eglSwapInterval(m_egl_display, 0) call
    // (egl_context_adapter.cpp's own header comment on that call) was
    // actually honored by this driver. The EGL 1.5 spec (sec. 3.10.3)
    // allows an implementation to ignore that call outright - when it
    // does, eglSwapBuffers() below falls back to a driver-internal
    // vsync wait with NO budget at all, on BOTH the vsync=off and
    // vsync=on paths (this class's own header comment on swap_
    // buffers()'s own D-W6b-6 contract). False here is a MEASURED,
    // named residual risk (tests/wait_points.txt classifies both
    // eglSwapBuffers() sites as `sem-teto-declarado` for exactly this
    // reason), not a crash and not silently assumed away.
    [[nodiscard]] bool swap_interval_honored() const noexcept { return m_swap_interval_honored; }

    // EGL-DEAD-DISPLAY-GUARD S2 (docs/plano-egl-dead-display-guard.md
    // sec. 3): mesma semântica do gêmeo Win32 (wgl_context_adapter.hpp,
    // "how many times this adapter's own swap_buffers() actually
    // called ::SwapBuffers()" - incrementado só quando a chamada
    // nativa TERMINOU em sucesso, nunca por tentativa) - "internal,
    // never installed" visibility, TEST-ONLY, mesma categoria de
    // pending_frame_callback()/swap_interval_honored() acima. Nunca
    // conta uma troca que a guarda de S1 recusou, mesmo que
    // eglSwapBuffers() tenha devolvido EGL_TRUE (o próprio defeito que
    // esta guarda existe para fechar, plano sec. 1.1).
    [[nodiscard]] std::uint32_t swap_calls_issued() const noexcept { return m_swap_calls_issued; }

    // TEST-ONLY, "internal, never installed" visibility - same shape as
    // pending_frame_callback()/swap_interval_honored() above (added
    // ONLY so a fixture can read this back; nothing inside this class
    // needs it exposed for its own sake). SURFACE-SIZE-POLICY-ADAPTER-
    // GAP (TODO.md, W6b): reads the REAL EGL surface geometry via
    // eglQuerySurface(EGL_WIDTH/EGL_HEIGHT) - the ONLY way a fixture
    // outside this adapter can confirm resize_surface_if_due() (private,
    // reached from swap_buffers() above) actually reached the driver
    // through a real wl_egl_window_resize() call, rather than trusting
    // this adapter's OWN bookkeeping (m_buffer_width/m_buffer_height),
    // which resize_surface_if_due() itself writes and so cannot prove
    // anything about whether the real call it makes still runs. {0, 0}
    // before a context is open (no surface to query yet).
    [[nodiscard]] std::pair<std::uint32_t, std::uint32_t> egl_surface_pixel_size() const noexcept;

    // R2D-BATCH B3c, the port's own name for the same reading (gl_context_adapter_port.hpp): the
    // drawing layer sizes its viewport by it. {0, 0} before a context is open.
    [[nodiscard]] std::pair<std::uint32_t, std::uint32_t> surface_pixel_size() const noexcept {
        return egl_surface_pixel_size();
    }

    // The wl_callback listener's own `done` callback (wayland-client's
    // C ABI - PUBLIC only so egl_context_adapter.cpp's own anonymous-
    // namespace listener constant can take its address from outside
    // this class, the SAME shape wayland_window_adapter's own listener
    // callbacks already document one file over).
    static void frame_callback_done(void *data, wl_callback *callback,
                                    std::uint32_t callback_data) noexcept;

  private:
    [[nodiscard]] gltfx_rslt<void> create_egl_display(wl_display *display) noexcept;
    [[nodiscard]] gltfx_rslt<void> choose_config(std::span<const gltfx_gfx_option_entry> options,
                                                 void *&out_config) noexcept;
    [[nodiscard]] gltfx_rslt<void> create_egl_window(wl_surface &surface, void *config,
                                                     std::uint32_t pixel_width,
                                                     std::uint32_t pixel_height,
                                                     bool srgb) noexcept;
    // D-SRGB2-7: eglCreateWindowSurface over `config`, a failure with the sRGB colorspace asked
    // classified by its EGL error code (egl_srgb_surface.hpp).
    [[nodiscard]] gltfx_rslt<void> create_window_surface(void *config, bool srgb) noexcept;
    // Reads the colorspace of m_egl_surface back and refuses unless it is sRGB.
    [[nodiscard]] gltfx_rslt<void> confirm_srgb_surface() noexcept;
    // Runs AFTER create_egl_window() above has already produced
    // m_egl_surface: eglCreateContext(3.3 core) over `config`, make it
    // current, then validate_gl_context_version() (gl_version_policy.
    // hpp, fatia 2b) against what the driver actually granted - never
    // trusting the REQUEST as proof of the RESULT. Also resolves
    // GL_RENDERER for gpu_kind_state's own "minimo honesto" (sec.
    // 10.3, D-W6b-13).
    [[nodiscard]] gltfx_rslt<void> create_context(void *config) noexcept;
    [[nodiscard]] bool resize_surface_if_due() noexcept;

    // EGL-DEAD-DISPLAY-GUARD S2 (docs/plano-egl-dead-display-guard.md
    // sec. 3, D-S2): the one presentation both branches of swap_buffers()
    // (vsync=on and vsync=off) call. It binds the five ports of
    // present_after_frame_request() (frame_request_present.hpp, D-W8-226),
    // which fixes the order: the wl_surface.frame request BEFORE
    // eglSwapBuffers(); connection_failure_if_dead() (S1) asked AFTER it,
    // whatever EGL answered (llvmpipe/swrast returns EGL_TRUE even over a
    // dead connection); and m_frame_sequence armed only after a swap that
    // succeeded, for a callback that exists; a callback that could not be
    // allocated is reported (frame_callback_request_failed, D-W8-F01), never
    // silent. The count of successful swaps stays here. `display` is always
    // the m_wl_display that open() took from the window (swap_buffers() reads
    // it once at the top).
    [[nodiscard]] gltfx_rslt<gltfx_present_outcome>
    present_through_egl(wl_display *display) noexcept;

    // D-W6b-6's own number, now a member instead of a swap_buffers()
    // local (LOOP-RUN fatia 7): present_would_skip() above and swap_
    // buffers() below both consult m_frame_sequence against this SAME
    // budget - two call sites reading one constant, never one literal
    // copied into two places.
    static constexpr std::uint32_t k_frame_callback_budget_ms = 100;

    void *m_egl_display = nullptr; // EGLDisplay
    void *m_egl_context = nullptr; // EGLContext
    void *m_egl_surface = nullptr; // EGLSurface
    wl_egl_window *m_egl_window = nullptr;
    wl_surface *m_surface = nullptr;    // borrowed from the window - never owned
    wl_display *m_wl_display = nullptr; // borrowed from the window - never owned
    // Borrowed too, never owned (context.hpp's own public precondition
    // already guarantees `window` outlives this context - the same
    // reasoning that makes egl_probe_smoke.cpp's own teardown-order
    // SIGSEGV, this file's own header comment, not a risk here):
    // swap_buffers() below takes NO parameters (gl_context_adapter_
    // port.hpp's own concept), so resize_surface_if_due() needs
    // somewhere to read the window's own CURRENT pixel_size() from
    // every frame - this pointer is that somewhere.
    wayland_window_adapter *m_window = nullptr;
    wl_callback *m_pending_frame_callback = nullptr;
    // D-W8-F12: whether frame_callback_request_failed was already reported for the current run of
    // failures on this surface (egl_wire_present_ports reports on the edge, never per frame).
    bool m_frame_request_failure_reported = false;

    frame_callback_sequence m_frame_sequence;
    gpu_kind_state m_gpu;

    std::uint32_t m_buffer_width = 0;
    std::uint32_t m_buffer_height = 0;

    bool m_vsync_on = true; // D-W6b-7's own default
    bool m_msaa_supported = false;
    // D-SRGB2-1: the three facts srgb_option_support() (gfx_format_decision.hpp) reads, written by
    // choose_config() and create_egl_window(), cleared by close().
    bool m_srgb_requested = false;
    bool m_srgb_advertised = false;
    bool m_srgb_confirmed = false;
    // INBOX (drenagem 06/09/2026): written once, by create_context()'s
    // own eglSwapInterval(m_egl_display, 0) call - see swap_interval_
    // honored()'s own header comment above for what false means.
    bool m_swap_interval_honored = false;
    // EGL-DEAD-DISPLAY-GUARD S2: written only by present_through_egl(),
    // only on the path that answers `presented` - see swap_calls_
    // issued()'s own header comment above.
    std::uint32_t m_swap_calls_issued = 0;
};

} // namespace glintfx::platform
