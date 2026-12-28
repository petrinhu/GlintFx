// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <chrono>
#include <cstdint>

#include <glintfx/core/err.hpp>

#include "platform/wayland/global_catalog.hpp"
#include "platform/wayland/incoming_poll_syscall.hpp"

// display_adapter.hpp - ARCH-PORTS (open/close/is_open) EXTENDED by
// WL-DISPLAY fatia B (TODO.md, GODS_LAWS.md GL-05): the same class now
// also owns the wl_registry created right after connecting, and the
// global_catalog (global_catalog.hpp) that registry's listener
// populates. This is the extension ARCH-PORTS's own header comment
// promised - same file, same directory, same src/platform/CMakeLists.txt
// branch - rather than a second, competing type.
//
// wl_display AND wl_registry both FORWARD-DECLARED, wayland-client.h
// NOT included here: the only thing this header needs to know about
// either is that a POINTER to one exists - both are opaque even in
// Wayland's own public API. Keeping <wayland-client.h> out of this
// header (it lives in display_adapter.cpp instead) means anything that
// only needs to know "a wayland_display_adapter exists and has this
// shape" - tests/display_port_concept_test.cpp among them - never has
// to put wayland-client's own include directory on its search path at
// all.
struct wl_display;
struct wl_registry;
struct wl_interface;

namespace glintfx::platform {

class wayland_display_adapter {
  public:
    // Starts CLOSED (m_display null) - default_initializable<A>, the
    // first half of display_connection_port, requires exactly this: a
    // default-constructed adapter that is_open() reports false for,
    // ready for open() to be called on it.
    wayland_display_adapter() noexcept = default;

    // PINNED, NEVER MOVABLE (FACADE-PIN, docs/plano-conserto-fachadas-
    // uaf.md sec. 6/7.2): copying a live wl_display handle would hand
    // two owners the same connection, same reasoning as before this
    // fatia. Moving is now ALSO deleted - open() (display_adapter.cpp)
    // registers this object's own address with libwayland-client's
    // registry listener (wl_registry_add_listener(..., this)), and a
    // move would leave that listener pointing at a dead stack address
    // (T0, this plan's own measurement: four pairs differed against
    // today's tree before this fatia). display_connection_port now
    // requires pinned_adapter<A> instead of std::movable<A> exactly so
    // a future adapter cannot reintroduce this by satisfying the port
    // with a movable type.
    wayland_display_adapter(const wayland_display_adapter &) = delete;
    wayland_display_adapter &operator=(const wayland_display_adapter &) = delete;
    wayland_display_adapter(wayland_display_adapter &&) = delete;
    wayland_display_adapter &operator=(wayland_display_adapter &&) = delete;

    // Closes whatever this adapter still owns - safe to run on a
    // moved-from or never-opened instance, because close() itself only
    // acts when m_display is non-null.
    ~wayland_display_adapter();

    // Attempts wl_display_connect(nullptr) (display_adapter.cpp: reads
    // the standard WAYLAND_DISPLAY/XDG_RUNTIME_DIR resolution every
    // Wayland client uses), then WL-DISPLAY fatia B: creates the
    // wl_registry, attaches this adapter's own listener, and performs
    // ONE wl_display_roundtrip() to close the initial burst of
    // `global` events every compositor emits right after get_registry
    // (w4-plano.md sec. 1.2/3.1.B) - by the time open() returns
    // successfully, globals() already holds every global that was
    // announced before this connection opened. GODS_LAWS.md GL-22: any
    // refusal along this path (connect refused, get_registry refused,
    // the roundtrip itself failing) comes back as
    // gltfx_err_code::platform_failure through the ordinary
    // gltfx_rslt<void> return channel - no exception, no abort, no
    // process-ending signal for a condition this adapter's own caller
    // is expected to handle. A failed open() tears down whatever it
    // had already created (registry destroyed, display disconnected)
    // before returning - is_open() reads false either way.
    [[nodiscard]] gltfx_rslt<void> open() noexcept;

    // Idempotent-safe: does nothing when already closed (is_open() is
    // false), so both the destructor above and display_connection<A>'s
    // own close_if_open() (display_connection.hpp) can call this
    // unconditionally without checking first themselves. Tears down in
    // the REVERSE order open() built things in (w4-plano.md sec. 1.2,
    // "teardown do SDL3 e ordem inversa da criacao"): the registry -
    // an object the connection owns - is destroyed BEFORE the
    // connection itself is disconnected.
    void close() noexcept;

    [[nodiscard]] bool is_open() const noexcept { return m_display != nullptr; }

    // GL-CONTEXT fatia 1 (docs/plano-w6b-placa-e-laco.md, G-1/F2): the
    // raw wl_display* this adapter owns, for a caller OUTSIDE this
    // class's own port contract that needs to hand it to a system API
    // that is not wl_registry/wl_compositor/wl_seat (D-W6b-1: the
    // EGL context lives in its own handle, opened FROM a window, not
    // inside gltfx_window itself) - eglGetPlatformDisplay(EGL_
    // PLATFORM_WAYLAND_KHR, wl_display*, ...) is the one call this
    // exists for today. Same "internal-only accessor, not a GODS_
    // LAWS.md GL-19 porta gorda concern" reasoning as registry_global/
    // registry_global_remove above (this whole class lives under
    // src/platform/, never under include/glintfx/) and the same shape
    // window_adapter.hpp's own surface() and win32's own native_
    // handle() already use for the analogous need.
    [[nodiscard]] wl_display *native_display() const noexcept { return m_display; }

    // FACADE-PIN (docs/plano-conserto-fachadas-uaf.md, T0): the first
    // of the four proxies tests/container/facade_pin_smoke.cpp's own
    // T0 compares against wl_proxy_get_user_data() - same "internal,
    // never installed" visibility native_display() above already has,
    // added ONLY so that fixture can read the registry proxy back;
    // nothing inside this class needs it exposed for its own sake.
    [[nodiscard]] wl_registry *registry() const noexcept { return m_registry; }

    // The catalog fatia A's global_catalog.hpp defines, populated by
    // the initial roundtrip above and kept current afterward by
    // global_remove events the (still out of scope for this fatia,
    // fatia D's own) event pump will dispatch. Read-only: nothing
    // outside this adapter is meant to insert or remove a global by
    // hand.
    [[nodiscard]] const global_catalog &globals() const noexcept { return m_globals; }

    // WL-WINDOW fatia W-A (docs/plano-w6a-janela.md fatia 3; plano W5
    // sec. 1.2): binds to a global this catalog already announced -
    // the one operation every later slice built on top of this
    // adapter (the shell, the seat) reaches for instead of calling
    // wl_registry_bind() by hand. `global` is a record the CALLER
    // already read from globals() (typically via find_by_interface());
    // `interface` is the generated protocol binding's own descriptor
    // for the type being bound (e.g. `wl_compositor_interface`);
    // `supported_version` is the highest version THIS BUILD of
    // glintfx understands for that interface.
    //
    // THE VERSION ACTUALLY REQUESTED is never `supported_version`
    // verbatim - it is global_catalog::clamp_version(supported_version,
    // global.version), the same helper globals()'s own header comment
    // already names as "every future bind call in this project is
    // expected to run through it". Binding a version the compositor
    // never announced is a protocol violation the compositor is
    // entitled to kill the connection over; clamping means a
    // compositor offering LESS than this build would like never turns
    // into that violation - it turns into a live, correctly reduced
    // proxy instead. clamp_version()'s own five cases (tests/
    // global_catalog_test.cpp) already cover both directions -
    // compositor offers more, compositor offers less - this method
    // adds no new version arithmetic of its own, only the call site.
    //
    // REFUSAL, NOT A NULL POINTER (docs/plano-w6a-janela.md sec.
    // "onde esta o perigo" item 1): a closed adapter, or one already
    // latched into has_fatal_error() by an earlier call, refuses with
    // an ordinary gltfx_rslt<void *> error - exactly the same shape
    // roundtrip()/pump_events() already use, never a null void* a
    // caller could dereference three calls later. wl_registry_bind()
    // itself failing to allocate a local proxy (the one way it can
    // return null on an otherwise-healthy connection) is treated the
    // same way: latched fatal, reported through the same channel,
    // never handed back as a bare nullptr success.
    [[nodiscard]] gltfx_rslt<void *> bind(const wayland_global &global,
                                          const wl_interface &interface,
                                          std::uint32_t supported_version) noexcept;

    // WL-DISPLAY fatia C: re-synchronizes with the compositor -
    // flushes any pending request, then blocks until every event
    // already in flight has been dispatched (wl_display_roundtrip's
    // own contract). Unlike the ONE roundtrip open() performs
    // internally to close the initial registry burst (fatia B), THIS
    // is the operation any later caller (WL-WINDOW, WL-SEAT) reaches
    // for whenever it needs to know a request has already been
    // processed by the compositor before moving on.
    //
    // FATAL IS FATAL (manpage wl_display(3), w4-plano.md sec. 3.1.C):
    // once ANY protocol operation on this connection returns -1, the
    // underlying wl_display becomes permanently unusable by
    // libwayland's own documented contract - calling anything else on
    // it is undefined behavior. This adapter LATCHES that fact
    // (has_fatal_error() below) the FIRST time it happens and never
    // calls into libwayland on this wl_display again afterward: every
    // subsequent call to this method short-circuits straight to
    // returning the SAME class of error, without a second real
    // roundtrip attempt on a connection already known to be dead.
    // GODS_LAWS.md GL-22/CORE-ERROR decision 1: NEVER aborts - the
    // refusal always comes back through gltfx_rslt<void>.
    [[nodiscard]] gltfx_rslt<void> roundtrip() noexcept;

    // True once a protocol operation on this connection has returned
    // -1 (see roundtrip()'s own comment above). Deliberately SEPARATE
    // from is_open(): the connection HANDLE is still owned and still
    // needs close() to free it either way - "can this connection still
    // be used for anything" and "is a handle still owned" are two
    // different questions, and is_open()'s own contract (ARCH-PORTS,
    // display_connection_port) does not change under this fatia.
    [[nodiscard]] bool has_fatal_error() const noexcept { return m_fatal; }

    // WL-DISPLAY fatia D: the NON-BLOCKING event pump - safe to call
    // every frame from a consumer's own loop without ever stalling it,
    // unlike roundtrip() above (which blocks until the compositor
    // answers). Implements the canonical prepare/flush/poll/read
    // sequence wl_display(3) documents as the ONLY safe way to
    // integrate Wayland's own event delivery into a caller-owned loop
    // (w4-plano.md sec. 1.1/3.1.D):
    //   1. wl_display_prepare_read(), looping through wl_display_
    //      dispatch_pending() first whenever the pending queue is
    //      non-empty (prepare_read() itself refuses while it is);
    //   2. wl_display_flush() - on EAGAIN (kernel send buffer full,
    //      NOT a failure), poll() for POLLOUT and retry, never give up
    //      silently (w4-plano.md sec. 3.4 armadilha 6: an unflushed
    //      request under load would sit stuck forever otherwise);
    //   3. poll() the connection fd for POLLIN with timeout ZERO - "is
    //      there anything to read RIGHT NOW", never wait for it;
    //   4. nothing ready -> wl_display_cancel_read() (the mandatory
    //      pairing for a prepare_read() that found nothing); something
    //      ready -> wl_display_read_events(), then wl_display_dispatch_
    //      pending() to process it.
    // Every one of the FOUR documented deadlock traps this sequence
    // exists to avoid (blocking dispatch between prepare_read and
    // read_events/cancel_read; prepare_read without its matching
    // read_events/cancel_read; manual poll() before dispatch without
    // this whole pattern; a fatal error silently ignored) is named,
    // by the trap it avoids, in display_adapter.cpp's own comment on
    // this method's body.
    [[nodiscard]] gltfx_rslt<void> pump_events() noexcept;

    // LOOP-RUN fatia 7 (docs/plano-w6b-fatias-6-8.md, D-W6b-50): the
    // SAME four-step sequence pump_events() above documents, with the
    // step-3 poll() timeout replaced by `budget_ms` instead of ZERO -
    // "is there anything to read, and if not, sleep for up to this
    // long rather than spinning". `budget_ms == 0` is DEFINED to be
    // exactly pump_events()'s own request (display_backend_port.hpp's
    // own header comment on this method) - pump_events() below is
    // implemented as this call with the bool discarded, never a
    // second, separately-maintained sequence. Returns whether at
    // least one event actually arrived and was dispatched before the
    // budget ran out - `false` is the ordinary, expected outcome of
    // an idle connection whose budget simply expired, never an error;
    // the same four fatal-connection paths pump_events() already
    // reports through the err() channel are the only way this returns
    // one. WL-WRITE-TIMEOUT-NAO-FATAL (TODO.md, 08/09/2026), REABRINDO
    // D-W6b-57's own conserto (07/09/2026): exhausting the write side
    // of the budget NEVER takes the err() path by itself anymore,
    // whether `budget_ms` is zero or not - flush_retry_policy.hpp's
    // own header comment carries the research and the two defects this
    // reverts.
    [[nodiscard]] gltfx_rslt<bool> wait_events(std::uint32_t budget_ms) noexcept;

    // registry_global()/registry_global_remove() are the wl_registry_
    // listener's own two callbacks (C function-pointer ABI). PUBLIC
    // ONLY so display_adapter.cpp's own anonymous-namespace
    // wl_registry_listener constant (`.global = &wayland_display_
    // adapter::registry_global`) can take their address from outside
    // the class - nothing else is meant to call these directly, and
    // this whole class is itself internal (src/platform/, never under
    // include/glintfx/), so this is not a GODS_LAWS.md GL-19 "porta
    // gorda" concern the way it would be on the actual public API
    // surface.
    static void registry_global(void *data, wl_registry *registry, std::uint32_t name,
                                const char *interface, std::uint32_t version) noexcept;
    static void registry_global_remove(void *data, wl_registry *registry,
                                       std::uint32_t name) noexcept;

  private:
    // pump_events()'s own four documented steps (display_adapter.cpp's
    // header comment on pump_events() names each by the deadlock trap
    // it avoids), split into one private method per step - GODS_LAWS.md
    // GL-17: pump_events() itself measured 47 real lines against this
    // project's 40-line ceiling, and the comment above it already
    // numbered the four steps by name, so the split follows exactly
    // that boundary rather than an arbitrary cut. Each method keeps the
    // m_fatal-latching and wl_display_cancel_read() pairing local to
    // the step that owns it.
    //
    // dispatch_ready_events(timeout_ms) - LOOP-RUN fatia 7, D-W6b-50:
    // the ONE place all four steps now run in sequence, parametrized by
    // the step-3 poll() timeout - pump_events() and wait_events()
    // above are both thin callers of this, at timeout_ms 0 and
    // budget_ms respectively, never two copies of the same sequence.
    [[nodiscard]] gltfx_rslt<bool> dispatch_ready_events(std::uint32_t timeout_ms) noexcept;
    [[nodiscard]] gltfx_rslt<void> drain_pending_and_prepare_read() noexcept;
    // `deadline` (LOOP-RUN fatia 7 conserto, D-W6b-57, 07/09/2026) comes
    // from dispatch_ready_events()'s own single shared clock, never a
    // fixed constant local to this method. WL-WRITE-TIMEOUT-NAO-FATAL
    // (TODO.md, 08/09/2026) dropped the `budget_ms` this method used to
    // also take: the return value's `false` (not an error) now means
    // the write side simply did not clear before `deadline`, period -
    // see this method's own .cpp header comment and flush_retry_
    // policy.hpp for why that is never fatal by itself anymore.
    [[nodiscard]] gltfx_rslt<bool>
    flush_with_retry(std::chrono::steady_clock::time_point deadline) noexcept;
    // Returns whether data is ready to read (true) or nothing arrived
    // (false, wl_display_cancel_read() already called) - the one step
    // whose "nothing to do" outcome is success, not an error, which is
    // why this is the one of the four returning gltfx_rslt<bool> rather
    // than gltfx_rslt<void>. `timeout_ms` (LOOP-RUN fatia 7; D-W6b-57's
    // own conserto, 07/09/2026): dispatch_ready_events()'s own
    // REMAINING time on the shared deadline after flush_with_retry()
    // already ran, never the caller's full budget a second time -
    // already 0 when pump_events()'s own zero budget was spent whole
    // on the flush, and shrinks for wait_events()'s own budget by
    // however long the flush itself took.
    //
    // CONT-WARMUP C-6, EMENDA (ordem do team-lead, /var/tmp/glintfx-
    // plan/impl-cont-warmup-c6.md's own "residual declarado" da
    // primeira rodada): `poll_impl`, com `&::poll` como padrão, é a
    // costura que tests/incoming_poll_wiring_test.cpp usa (via a
    // `friend` abaixo) para chamar esta função REAL com cada desfecho
    // do `::poll()` fabricado, sem depender do kernel - nenhum
    // parâmetro novo muda o comportamento de nenhum chamador real
    // (todos usam o padrão).
    [[nodiscard]] gltfx_rslt<bool>
    wait_for_incoming_data(std::uint32_t timeout_ms,
                           incoming_poll_syscall_fn poll_impl = &::poll) noexcept;
    [[nodiscard]] gltfx_rslt<void> read_and_dispatch_incoming() noexcept;
    // PUMP-DRAIN: repete só a leitura enquanto já há dado no socket, sem
    // espera e sem escrita, até kMaxIncomingReadsPerPump leituras no total.
    [[nodiscard]] gltfx_rslt<void> read_queued_incoming() noexcept;

    // CONT-WARMUP C-6, EMENDA: acesso de teste, nada mais - o teste de
    // fiação precisa chamar drain_pending_and_prepare_read() e
    // wait_for_incoming_data() diretamente (os dois privados, por
    // desenho: nenhum consumidor externo deveria chamá-los fora da
    // sequência de quatro passos que dispatch_ready_events() garante)
    // e precisa montar um m_display de teste via wl_display_connect_
    // to_fd() (open() só conecta via wl_display_connect(nullptr) real).
    // Nada disto sai de src/ nem toca include/glintfx/ - GODS_LAWS.md
    // GL-19 continua intacto.
    friend struct incoming_poll_wiring_test_access;

    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    global_catalog m_globals;
    bool m_fatal = false;
};

} // namespace glintfx::platform
