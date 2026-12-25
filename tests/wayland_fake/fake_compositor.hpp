// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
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
#include <string>
#include <vector>

namespace wl_fake {

// What the fake does when a client asks for a frame callback (wl_surface.frame).
enum class frame_policy {
    answer_done, // done(time) and delete_id, at once: the normal compositor
    hold,        // keep the callback pending until release_held(): the stalled compositor
    answer_error_keep_open, // wl_display.error on the surface, connection left open
    error_then_close,       // wl_display.error on the surface, then the socket is closed
    close_connection,       // no answer at all, the socket is closed
    answer_after_commit     // done is sent when the client next commits, not at the frame (R2, E4)
};

// What the fake does when a client commits a surface (wl_surface.commit).
enum class commit_policy {
    none,            // the commit is only counted
    error_keep_open, // wl_display.error on the surface, connection left open (E7)
    close_connection // the socket is closed on the commit (E8)
};

struct fake_config {
    frame_policy frames = frame_policy::answer_done;
    // callback_data of every done event this fake sends (the time the test asserts on).
    std::uint32_t done_data = 0;
    // R2 additions, appended: the defaults keep the R1 behaviour unchanged.
    bool shm = false;             // announce wl_shm (its format events are sent on bind)
    bool xdg = false;             // announce xdg_wm_base (the window shell)
    bool release_buffers = false; // send wl_buffer.release right after a buffer commit
    commit_policy on_commit = commit_policy::none;
    // E10: after this many commits with a buffer, send an xdg configure of 320 x 240 (0 = never).
    std::uint32_t resize_after_commits = 0;
    // WL-SINGLE-FRAME-CALLBACK, appended: when set, xdg_toplevel.set_minimized switches the frame
    // policy to hold (the KWin behaviour measured in logs-par/medir-1.log, F5). Default false.
    bool hold_on_minimize = false;
    // WL-POINTER atoms 10 and 11, appended: announce wl_seat (its capabilities event says pointer,
    // and get_pointer creates a wl_pointer) and wp_cursor_shape_manager_v1 (get_pointer creates a
    // device, and set_shape is counted). Both default off, so the R1 and R2 cases are unchanged.
    bool seat = false;
    bool cursor_shape = false;
    // WL-KEYBOARD atom 4, appended: wl_seat also announces the keyboard capability, and
    // get_keyboard creates a wl_keyboard. Default off.
    bool keyboard = false;
};

// One commit that carried a buffer: its geometry, and the serials on each side of the commit (E10).
struct commit_record {
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::uint32_t acked_serial = 0;     // last ack_configure received before this commit
    std::uint32_t configure_serial = 0; // last xdg_surface.configure sent before this commit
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
    std::size_t held_now = 0;           // callbacks pending on the fake at the instant of this read
    std::uint32_t last_frame_callback_id = 0;
    std::uint32_t surface_id = 0;
    bool malformed = false;         // the client wrote a message the fake cannot parse
    bool connection_closed = false; // the fake closed its end (by policy, or the client did)
    // R2 additions, appended.
    std::size_t shm_pool_created = 0;
    std::size_t buffer_created = 0;
    std::size_t attach = 0;
    std::size_t damage_buffer = 0;
    std::size_t commit = 0;             // every wl_surface.commit
    std::size_t commit_with_buffer = 0; // commits that had a buffer attached
    std::size_t buffer_release_sent = 0;
    std::size_t configure_sent = 0; // xdg_surface.configure sent
    std::size_t ack_configure = 0;  // xdg_surface.ack_configure received
    std::uint32_t last_ack_serial = 0;
    std::uint32_t last_configure_serial = 0;
    // The last committed buffer, read by the fake through the pool's fd: its geometry and the
    // value of its centre pixel as the client wrote it (format as declared in create_buffer).
    bool pixel_valid = false;
    std::uint32_t pixel_value = 0;
    std::uint32_t pixel_format = 0;
    std::int32_t buffer_width = 0;
    std::int32_t buffer_height = 0;
    // Request order, one "interface.request" entry per client request, in arrival order (E2).
    std::vector<std::string> requests;
    // Requests the fake does not know (GL-40: an unknown request fails the case, never ignored).
    std::vector<std::string> unknown;
    // One entry per commit with a buffer, in arrival order (E10).
    std::vector<commit_record> buffer_commits;
    // WL-SINGLE-FRAME-CALLBACK, appended: the largest number of frame callbacks held at once.
    std::size_t held_max = 0;
    // WL-POINTER, appended: wl_pointer.set_cursor serials, and wp_cursor_shape_device_v1.set_shape
    // serials with their shape values, in arrival order.
    std::size_t pointer_created = 0;
    std::size_t cursor_device_created = 0;
    std::size_t keyboard_created = 0;
    std::vector<std::uint32_t> set_cursor_serials;
    std::vector<std::uint32_t> set_shape_serials;
    std::vector<std::uint32_t> set_shape_values;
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

    // Sends wl_pointer.enter to the client's pointer, naming the last surface the client created
    // and the point (0, 0). Nothing is sent when there is no pointer.
    void send_pointer_enter(std::uint32_t serial) noexcept;

    // Changes the frame policy from now on (R2, E5: hold, then answer once released).
    void set_frames(frame_policy policy) noexcept;

  private:
    struct impl;
    std::unique_ptr<impl> impl_;
};

} // namespace wl_fake
