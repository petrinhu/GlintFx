// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// tests/wayland_fake/fake_compositor.hpp - WL-REAL-PORTS-UNIT-PROOF (R1): a Wayland compositor
// made of wire bytes, in a thread of the test process, on the server end of a socketpair().
//
// It answers only what the R1 cases need: wl_display.get_registry (announces one global,
// wl_compositor), wl_registry.bind, wl_compositor.create_surface, wl_surface.frame (answered by
// the frame policy) and wl_surface.damage (counted, never answered). Every message it reads is
// counted by interface and by kind, so a case can show how many messages reached the fake (GODS_
// LAWS.md GL-40: a case that ends with zero received messages fails).
//
// Dependency zero (GL-07): this file uses only POSIX sockets and the wire format of
// wayland.xml. No libwayland-server, no relay from tests/container/ (that relay observes and
// forwards; it does not answer). The other end of the socketpair is the real libwayland-client,
// which rejects a malformed byte out loud, so a wrong encoding here cannot pass silently.
//
// Threading: one worker thread owns the server fd. Every field it shares with the test thread is
// read or written under one mutex. Every wait the thread makes has a fixed ceiling (poll with a
// timeout, a send timeout), never an unbounded block.

#include <cstddef>
#include <cstdint>
#include <memory>

namespace wl_fake {

// What the fake does when a client asks for a frame callback (wl_surface.frame).
enum class frame_policy {
    answer_done, // done(time) and delete_id, at once: the normal compositor
    hold,        // keep the callback pending until release_held(): the stalled compositor
    answer_error_keep_open, // wl_display.error on the surface, connection left open
    error_then_close,       // wl_display.error on the surface, then the socket is closed
    close_connection        // no answer at all, the socket is closed
};

struct fake_config {
    frame_policy frames = frame_policy::answer_done;
    // callback_data of every done event this fake sends (the time the test asserts on).
    std::uint32_t done_data = 0;
};

// A snapshot of what the fake saw and sent. Read under the fake's mutex.
struct fake_counts {
    std::size_t messages = 0; // complete client messages parsed, all interfaces
    std::size_t get_registry = 0;
    std::size_t bind = 0;
    std::size_t create_surface = 0;
    std::size_t frame = 0;
    std::size_t damage = 0;
    std::size_t other = 0;
    std::size_t done_sent = 0;
    std::size_t delete_id_sent = 0;
    std::size_t error_sent = 0;
    std::size_t held_at_last_frame = 0; // callbacks pending on the fake when the last frame arrived
    std::uint32_t last_frame_callback_id = 0;
    std::uint32_t surface_id = 0;
    bool malformed = false;         // the client wrote a message the fake cannot parse
    bool connection_closed = false; // the fake closed its end (by policy, or the client did)
};

class fake_compositor {
  public:
    // Takes ownership of server_fd, closes it on destruction.
    fake_compositor(int server_fd, fake_config config) noexcept;
    ~fake_compositor();

    fake_compositor(const fake_compositor &) = delete;
    fake_compositor &operator=(const fake_compositor &) = delete;
    fake_compositor(fake_compositor &&) = delete;
    fake_compositor &operator=(fake_compositor &&) = delete;

    // While stalled, the fake stops reading the socket (the client's send buffer fills up).
    void stall_reads(bool stalled) noexcept;

    // Sends done + delete_id for every held callback, in arrival order.
    void release_held() noexcept;

    [[nodiscard]] fake_counts counts() const noexcept;

  private:
    struct impl;
    std::unique_ptr<impl> impl_;
};

} // namespace wl_fake
