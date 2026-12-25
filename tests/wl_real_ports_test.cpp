// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <optional>
#include <string_view>
#include <utility>

#include <sys/socket.h>
#include <unistd.h>

#include <wayland-client.h>

#include "glintfx/core/err.hpp"
#include "glintfx/core/log/sink.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/egl_present_wire.hpp"
#include "platform/wayland/frame_request_present.hpp"
#include "wayland_fake/fake_compositor.hpp"

// wl_real_ports_test.cpp - WL-REAL-PORTS-UNIT-PROOF, fatia R1 (ordem .trabalho/w9b/
// ordem-wl-real-ports-r1.md, section 2). Each case connects the REAL libwayland-client to one end
// of a socketpair() by wl_display_connect_to_fd(), with the fake compositor (tests/wayland_fake/)
// on the other end, and calls the real_* ports of egl_present_wire.hpp against it. No
// ambient display variable, no null-name connect, no host runtime directory, no EGL call, no
// window, no container (GODS_LAWS.md GL-09; this suite runs on the computer, under the heavy-job
// queue).
//
// The oracle of each case is the protocol (wayland.xml), the contract written in the header of the
// function under test, or the arithmetic of the case itself; never the output of the code under
// test copied back. Every wait has a fixed ceiling (pump_until: k_pump_rounds x k_pump_budget_ms).
//
// Coverage map (the seven wire bodies; real_egl_swap_buffers is R2, in the container):
//   real_surface_frame               C1, C2, C3, C4, C5, C6, C7
//   real_callback_add_listener       C1, C3, C4, C5, C6, C7
//   real_callback_destroy            C3
//   real_poll_for                    C1, C2, C3, C4, C5, C6, C7
//   real_now_ns                      C2, C7
//   real_connection_failure_if_dead  C1, C4, C5, C6, C7
//   real_report_frame_callback_request_failed   C8

namespace {

using glintfx::gltfx_log_event;
using glintfx::gltfx_log_set_sink;
using glintfx::gltfx_log_severity;
using glintfx::gltfx_log_sink;
using glintfx::platform::k_frame_callback_request_failed_event;
using glintfx::platform::real_callback_add_listener;
using glintfx::platform::real_callback_destroy;
using glintfx::platform::real_connection_failure_if_dead;
using glintfx::platform::real_now_ns;
using glintfx::platform::real_poll_for;
using glintfx::platform::real_report_frame_callback_request_failed;
using glintfx::platform::real_surface_frame;
using wl_fake::fake_compositor;
using wl_fake::fake_config;
using wl_fake::fake_counts;
using wl_fake::frame_policy;

constexpr int k_pump_rounds = 50;
constexpr std::uint32_t k_pump_budget_ms = 100;
constexpr std::int64_t k_ns_per_ms = 1000000;
constexpr std::int64_t k_wait_ceiling_ms = 3000;
constexpr std::int64_t k_cpu_ceiling_ms = 100;
constexpr std::uint32_t k_held_budget_ms = 300;

// Bounded: at most k_pump_rounds polls of k_pump_budget_ms each, then the predicate decides.
template <class Predicate> bool pump_until(wl_display *display, Predicate done) {
    for (int round = 0; round < k_pump_rounds; ++round) {
        if (done()) {
            return true;
        }
        (void)real_poll_for(display, k_pump_budget_ms);
    }
    return done();
}

std::int64_t thread_cpu_ns() {
    timespec spent{};
    ::clock_gettime(CLOCK_THREAD_CPUTIME_ID, &spent);
    return static_cast<std::int64_t>(spent.tv_sec) * 1000000000 + spent.tv_nsec;
}

struct globals_state {
    std::uint32_t compositor_name = 0;
};

void on_global(void *data, wl_registry *, std::uint32_t name, const char *interface,
               std::uint32_t) {
    auto *globals = static_cast<globals_state *>(data);
    if (std::strcmp(interface, "wl_compositor") == 0) {
        globals->compositor_name = name;
    }
}

void on_global_remove(void *, wl_registry *, std::uint32_t) {}

const wl_registry_listener k_registry_listener{&on_global, &on_global_remove};

struct frame_state {
    int done_count = 0;
    std::uint32_t last_time = 0;
};

void on_done(void *data, wl_callback *, std::uint32_t callback_data) {
    auto *state = static_cast<frame_state *>(data);
    ++state->done_count;
    state->last_time = callback_data;
}

const wl_callback_listener k_frame_listener{&on_done};

// Client end and server end of one stream socket, both with small kernel buffers when asked, so a
// flood of requests can fill them (C6).
std::pair<int, int> make_socket_pair(bool small_buffers) {
    int fds[2] = {-1, -1};
    GLINTFX_CHECK(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);
    if (small_buffers) {
        const int size = 4096;
        for (const int fd : fds) {
            ::setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &size, sizeof size);
            ::setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &size, sizeof size);
        }
    }
    return {fds[0], fds[1]};
}

// One real libwayland client wired to one fake compositor, RAII: the display is disconnected
// (which closes the client end), then the fake joins its thread and closes the server end.
class wire_session {
  public:
    explicit wire_session(const fake_config &config, bool small_buffers = false)
        : fds_(make_socket_pair(small_buffers)), fake_(fds_.second, config) {
        display_ = wl_display_connect_to_fd(fds_.first);
        GLINTFX_CHECK(display_ != nullptr);
        registry_ = wl_display_get_registry(display_);
        GLINTFX_CHECK(registry_ != nullptr);
        GLINTFX_CHECK(wl_registry_add_listener(registry_, &k_registry_listener, &globals_) == 0);
        GLINTFX_CHECK(pump_until(display_, [&] { return globals_.compositor_name != 0; }));
        compositor_ = static_cast<wl_compositor *>(
            wl_registry_bind(registry_, globals_.compositor_name, &wl_compositor_interface, 4));
        GLINTFX_CHECK(compositor_ != nullptr);
        surface_ = wl_compositor_create_surface(compositor_);
        GLINTFX_CHECK(surface_ != nullptr);
        GLINTFX_CHECK(pump_until(display_, [&] { return fake_.counts().create_surface == 1; }));
    }

    ~wire_session() {
        // libwayland does not free the proxies the application created: destroy them locally
        // (no wire message, the peer may already be gone), then disconnect.
        if (surface_ != nullptr) {
            wl_proxy_destroy(reinterpret_cast<wl_proxy *>(surface_));
        }
        if (compositor_ != nullptr) {
            wl_proxy_destroy(reinterpret_cast<wl_proxy *>(compositor_));
        }
        if (registry_ != nullptr) {
            wl_proxy_destroy(reinterpret_cast<wl_proxy *>(registry_));
        }
        if (display_ != nullptr) {
            wl_display_disconnect(display_);
        }
    }

    wire_session(const wire_session &) = delete;
    wire_session &operator=(const wire_session &) = delete;
    wire_session(wire_session &&) = delete;
    wire_session &operator=(wire_session &&) = delete;

    [[nodiscard]] wl_display *display() const noexcept { return display_; }
    [[nodiscard]] wl_surface *surface() const noexcept { return surface_; }
    [[nodiscard]] fake_compositor &fake() noexcept { return fake_; }

  private:
    std::pair<int, int> fds_;
    fake_compositor fake_;
    globals_state globals_;
    wl_display *display_ = nullptr;
    wl_registry *registry_ = nullptr;
    wl_compositor *compositor_ = nullptr;
    wl_surface *surface_ = nullptr;
};

// The per-case evidence line (GL-40): what the fake received and sent, read by a human in the log.
void report(std::string_view case_name, const fake_counts &counts) {
    std::printf("wl_real_ports %.*s: messages=%zu get_registry=%zu bind=%zu create_surface=%zu "
                "frame=%zu damage=%zu done_sent=%zu delete_id_sent=%zu error_sent=%zu "
                "held_at_last_frame=%zu malformed=%d\n",
                static_cast<int>(case_name.size()), case_name.data(), counts.messages,
                counts.get_registry, counts.bind, counts.create_surface, counts.frame,
                counts.damage, counts.done_sent, counts.delete_id_sent, counts.error_sent,
                counts.held_at_last_frame, counts.malformed ? 1 : 0);
}

// C1 - wl_surface.frame reaches the wire once, with a new id, and the done arrives with the time
// the fake sent. Oracle: wayland.xml (frame carries a new_id; done carries callback_data).
GLINTFX_TEST(c1_frame_request_goes_on_the_wire_once_and_its_done_carries_the_sent_time) {
    wire_session session(fake_config{frame_policy::answer_done, 0x5EEDU});
    frame_state state;
    wl_callback *callback = real_surface_frame(session.surface());
    GLINTFX_CHECK(callback != nullptr);
    // Saved now: after delete_id the proxy is gone and must not be touched again.
    const std::uint32_t callback_id = wl_proxy_get_id(reinterpret_cast<wl_proxy *>(callback));
    GLINTFX_CHECK(real_callback_add_listener(callback, &k_frame_listener, &state) == 0);
    GLINTFX_CHECK(pump_until(session.display(), [&] { return state.done_count >= 1; }));

    const fake_counts counts = session.fake().counts();
    report("c1", counts);
    GLINTFX_CHECK(counts.frame == 1);
    GLINTFX_CHECK(counts.last_frame_callback_id == callback_id);
    GLINTFX_CHECK(state.done_count == 1);
    GLINTFX_CHECK(state.last_time == 0x5EEDU);
    GLINTFX_CHECK(!real_connection_failure_if_dead(session.display()).has_value());
    real_callback_destroy(
        callback); // answered: wl_callback is a destructor event, the app frees it
}

// C2 - a compositor that holds the frame callback: real_poll_for returns when the budget ends,
// by the real clock, with the callback not delivered and without a busy loop. Oracle: the budget
// is the ceiling (frame_callback_wait.hpp: "the budget is the ceiling of this wait"); the CPU
// floor is the case's own arithmetic (a wait that spins would burn about its whole budget).
GLINTFX_TEST(c2_a_held_frame_callback_ends_the_wait_at_the_budget_without_spinning) {
    wire_session session(fake_config{frame_policy::hold, 0x2U});
    frame_state state;
    wl_callback *callback = real_surface_frame(session.surface());
    GLINTFX_CHECK(callback != nullptr);
    GLINTFX_CHECK(real_callback_add_listener(callback, &k_frame_listener, &state) == 0);
    GLINTFX_CHECK(
        pump_until(session.display(), [&] { return session.fake().counts().frame == 1; }));

    const std::int64_t cpu_before = thread_cpu_ns();
    const std::int64_t wall_before = real_now_ns();
    GLINTFX_CHECK(real_poll_for(session.display(), k_held_budget_ms)); // nothing yet: true
    const std::int64_t elapsed_ms = (real_now_ns() - wall_before) / k_ns_per_ms;
    const std::int64_t cpu_ms = (thread_cpu_ns() - cpu_before) / k_ns_per_ms;
    // poll() counts in whole milliseconds, so the floor allows one millisecond of rounding.
    GLINTFX_CHECK(elapsed_ms + 1 >= static_cast<std::int64_t>(k_held_budget_ms));
    GLINTFX_CHECK(elapsed_ms < k_wait_ceiling_ms);
    GLINTFX_CHECK(cpu_ms < k_cpu_ceiling_ms);
    GLINTFX_CHECK(state.done_count == 0);

    session.fake().release_held();
    GLINTFX_CHECK(pump_until(session.display(), [&] { return state.done_count >= 1; }));
    report("c2", session.fake().counts());
    GLINTFX_CHECK(state.last_time == 0x2U);
    real_callback_destroy(callback); // answered: the app frees the proxy after its done
}

// C3 - a pending callback is destroyed locally and a new frame is requested; the fake then sends
// the done for the old id. Oracle: libwayland drops events for a destroyed proxy, so the old
// listener never runs; the new one runs once. The fake counts the callbacks pending on its side
// when the second request arrived: both, so 2 (the count is reported, not asserted as a property;
// the one-pending rule is WL-SINGLE-FRAME-CALLBACK's, not this case's).
GLINTFX_TEST(c3_a_destroyed_pending_callback_never_reaches_its_old_listener) {
    wire_session session(fake_config{frame_policy::hold, 0x3U});
    frame_state old_state;
    frame_state new_state;
    wl_callback *first = real_surface_frame(session.surface());
    GLINTFX_CHECK(first != nullptr);
    GLINTFX_CHECK(real_callback_add_listener(first, &k_frame_listener, &old_state) == 0);
    GLINTFX_CHECK(
        pump_until(session.display(), [&] { return session.fake().counts().frame == 1; }));

    real_callback_destroy(first); // local proxy only: no wire message (wayland.xml has no destroy)
    wl_callback *second = real_surface_frame(session.surface());
    GLINTFX_CHECK(second != nullptr);
    GLINTFX_CHECK(real_callback_add_listener(second, &k_frame_listener, &new_state) == 0);
    GLINTFX_CHECK(
        pump_until(session.display(), [&] { return session.fake().counts().frame == 2; }));

    GLINTFX_CHECK(session.fake().counts().held_at_last_frame == 2);
    session.fake().release_held(); // done(old), delete_id(old), done(new), delete_id(new)
    GLINTFX_CHECK(pump_until(session.display(), [&] { return new_state.done_count >= 1; }));
    (void)real_poll_for(session.display(),
                        k_pump_budget_ms); // one more round: the old done lands here
    const fake_counts counts = session.fake().counts();
    report("c3", counts);
    GLINTFX_CHECK(old_state.done_count == 0);
    GLINTFX_CHECK(new_state.done_count == 1);
    GLINTFX_CHECK(new_state.last_time == 0x3U);
    real_callback_destroy(second); // answered: the app frees the proxy after its done
}

// C4 - a protocol error with the connection open. Oracle: wayland.xml (wl_display.error names the
// object; the interface of that object is what the client must report) and connection_failure.hpp
// (a dead connection reports the os error EPROTO and the rejected interface).
GLINTFX_TEST(c4_a_protocol_error_is_reported_as_a_protocol_error_naming_the_surface) {
    wire_session session(fake_config{frame_policy::answer_error_keep_open});
    wl_callback *callback = real_surface_frame(session.surface());
    GLINTFX_CHECK(callback != nullptr);
    GLINTFX_CHECK(!real_poll_for(session.display(), 2000)); // the error is dispatched: false

    const auto dead = real_connection_failure_if_dead(session.display());
    report("c4", session.fake().counts());
    GLINTFX_CHECK(dead.has_value());
    GLINTFX_CHECK(dead->os_error_code() == EPROTO);
    GLINTFX_CHECK(dead->rejected_value() == "wl_surface");
    real_callback_destroy(callback); // never answered: the proxy is ours to free
}

// C5 - the fake sends the error and closes before the client reads; the client writes one more
// request and reads again. Oracle: the same as C4 (the error stays a protocol error; a later
// EPIPE must not replace it, which is the technique of libwayland's error_code_after_epipe).
GLINTFX_TEST(c5_a_protocol_error_followed_by_close_stays_a_protocol_error) {
    wire_session session(fake_config{frame_policy::error_then_close});
    wl_callback *first = real_surface_frame(session.surface());
    GLINTFX_CHECK(first != nullptr);
    GLINTFX_CHECK(!real_poll_for(session.display(), 2000)); // the error arrives, the fake closes

    wl_callback *after_close =
        real_surface_frame(session.surface()); // the client writes after the close
    GLINTFX_CHECK(after_close != nullptr);
    GLINTFX_CHECK(!real_poll_for(session.display(), 200));

    const auto dead = real_connection_failure_if_dead(session.display());
    report("c5", session.fake().counts());
    GLINTFX_CHECK(session.fake().counts().connection_closed);
    GLINTFX_CHECK(dead.has_value());
    GLINTFX_CHECK(dead->os_error_code() == EPROTO);
    GLINTFX_CHECK(dead->rejected_value() == "wl_surface");
    real_callback_destroy(after_close);
    real_callback_destroy(first);
}

// C6 - the fake stops reading until the client's send buffer is full; the client's transient
// EAGAIN must not mark the connection dead, and once the fake reads again the connection still
// carries a frame to its done. Oracle: connection_failure.hpp (dead means wl_display_get_error()
// is set, and EAGAIN is not an error of the wire). The first poll returning false is the evidence
// the write side really was full (4000 requests against 4 KiB buffers); without it the case would
// pass on an empty flood.
GLINTFX_TEST(c6_a_transient_eagain_on_a_full_socket_does_not_mark_the_connection_dead) {
    wire_session session(fake_config{frame_policy::answer_done, 0x6U}, true);
    constexpr int k_flood = 4000;
    session.fake().stall_reads(true);
    for (int i = 0; i < k_flood; ++i) {
        wl_surface_damage(session.surface(), 0, 0, 1, 1);
    }
    const bool first_poll = real_poll_for(session.display(), 200);
    GLINTFX_CHECK(!first_poll); // the write side could not drain within the budget
    GLINTFX_CHECK(!real_connection_failure_if_dead(session.display()).has_value());

    session.fake().stall_reads(false);
    GLINTFX_CHECK(
        pump_until(session.display(), [&] { return session.fake().counts().damage == k_flood; }));
    frame_state state;
    wl_callback *callback = real_surface_frame(session.surface());
    GLINTFX_CHECK(callback != nullptr);
    GLINTFX_CHECK(real_callback_add_listener(callback, &k_frame_listener, &state) == 0);
    GLINTFX_CHECK(pump_until(session.display(), [&] { return state.done_count >= 1; }));
    report("c6", session.fake().counts());
    GLINTFX_CHECK(state.last_time == 0x6U);
    GLINTFX_CHECK(!real_connection_failure_if_dead(session.display()).has_value());
    real_callback_destroy(callback); // answered: the app frees the proxy after its done
}

// C7 - the fake closes in the middle of a wait. Oracle: the wait ends before its budget (the
// socket is gone, nothing to wait for), and the failure is a lost connection, not a protocol
// error (no wl_display.error was sent). The sanitizer run (preci --sanitizer-only) is what checks
// that nothing leaks on this path.
GLINTFX_TEST(c7_a_close_in_the_middle_of_a_wait_ends_the_wait_as_a_lost_connection) {
    wire_session session(fake_config{frame_policy::close_connection});
    frame_state state;
    wl_callback *callback = real_surface_frame(session.surface());
    GLINTFX_CHECK(callback != nullptr);
    GLINTFX_CHECK(real_callback_add_listener(callback, &k_frame_listener, &state) == 0);

    constexpr std::uint32_t k_budget_ms = 3000;
    const std::int64_t wall_before = real_now_ns();
    GLINTFX_CHECK(!real_poll_for(session.display(), k_budget_ms));
    const std::int64_t elapsed_ms = (real_now_ns() - wall_before) / k_ns_per_ms;
    const auto dead = real_connection_failure_if_dead(session.display());
    report("c7", session.fake().counts());
    GLINTFX_CHECK(elapsed_ms < static_cast<std::int64_t>(k_budget_ms));
    GLINTFX_CHECK(dead.has_value());
    GLINTFX_CHECK(dead->os_error_code() != EPROTO);
    GLINTFX_CHECK(state.done_count == 0);
    real_callback_destroy(callback); // never answered: the proxy is ours to free
}

// Recording sink, as frame_request_present_test reads the same event back.
struct received_event {
    int count = 0;
    gltfx_log_severity severity = gltfx_log_severity::trace;
    bool name_matches = false;
    std::size_t field_count = 99;
};

void recording_sink(void *sink_context, const gltfx_log_event &event) noexcept {
    auto *received = static_cast<received_event *>(sink_context);
    ++received->count;
    received->severity = event.severity();
    received->name_matches = event.name() == k_frame_callback_request_failed_event;
    received->field_count = event.fields().size();
}

// C8 - the failure report of a frame request, through the real port, reaches a registered sink
// once. Oracle: frame_request_present.hpp:41 (the event goes out, the presentation goes on).
// Deviation, declared: this case puts nothing new on the wire. Its own effect is checked instead:
// the report leaves the connection usable, so a frame request made after it still gets its done.
GLINTFX_TEST(c8_the_frame_request_failure_report_reaches_the_sink_once) {
    wire_session session(fake_config{frame_policy::answer_done});
    received_event received;
    gltfx_log_set_sink(gltfx_log_sink{});
    gltfx_log_set_sink(gltfx_log_sink{&recording_sink, &received, gltfx_log_severity::trace});
    real_report_frame_callback_request_failed();
    gltfx_log_set_sink(gltfx_log_sink{});

    const fake_counts counts = session.fake().counts();
    report("c8", counts);
    GLINTFX_CHECK(received.count == 1);
    GLINTFX_CHECK(received.severity == gltfx_log_severity::warn);
    GLINTFX_CHECK(received.name_matches);
    GLINTFX_CHECK(received.field_count == 0);
    // The presentation goes on: the report did not kill the connection, and a new frame request
    // still reaches its done (frame_request_present.hpp:41).
    GLINTFX_CHECK(!real_connection_failure_if_dead(session.display()).has_value());
    frame_state after;
    wl_callback *callback = real_surface_frame(session.surface());
    GLINTFX_CHECK(callback != nullptr);
    GLINTFX_CHECK(real_callback_add_listener(callback, &k_frame_listener, &after) == 0);
    GLINTFX_CHECK(pump_until(session.display(), [&] { return after.done_count >= 1; }));
    real_callback_destroy(callback); // answered: the app frees the proxy after its done
}

} // namespace
