// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "wayland_fake/fake_compositor.hpp"

#include <atomic>
#include <cerrno>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <poll.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <unistd.h>

// Wire format (wayland.xml, the wire protocol section): every message is a header of two 32-bit
// words, the object id, then (size << 16 | opcode), followed by the arguments. Integers and
// object ids are 32-bit, a string is a 32-bit length (counting the terminating NUL) followed by
// the bytes padded to a multiple of four, an array is a 32-bit length followed by its bytes padded
// the same way. A file descriptor does not travel in the body: it rides in SCM_RIGHTS ancillary
// data of the same sendmsg(), and the body only says where it goes (wl_shm.create_pool).
// The byte order is the host's, both ends being local.
//
// Opcodes are the ones of wayland.xml and xdg-shell.xml, read from the installed files (R2).
namespace wl_fake {
namespace {

constexpr std::uint32_t k_display_id = 1;
constexpr std::uint32_t k_op_display_error = 0;
constexpr std::uint32_t k_op_display_delete_id = 1;
constexpr std::uint32_t k_op_display_sync = 0;
constexpr std::uint32_t k_op_display_get_registry = 1;
constexpr std::uint32_t k_op_registry_global = 0;
constexpr std::uint32_t k_op_registry_bind = 0;
constexpr std::uint32_t k_op_compositor_create_surface = 0;
constexpr std::uint32_t k_op_surface_attach = 1;
constexpr std::uint32_t k_op_surface_damage = 2;
constexpr std::uint32_t k_op_surface_frame = 3;
constexpr std::uint32_t k_op_surface_commit = 6;
constexpr std::uint32_t k_op_surface_damage_buffer = 9;
constexpr std::uint32_t k_op_surface_set_buffer_scale = 8;
constexpr std::uint32_t k_op_shm_create_pool = 0;
constexpr std::uint32_t k_op_pool_create_buffer = 0;
constexpr std::uint32_t k_op_buffer_release = 0;
constexpr std::uint32_t k_op_wm_base_get_xdg_surface = 2;
constexpr std::uint32_t k_op_wm_base_pong = 3;
constexpr std::uint32_t k_op_xdg_surface_get_toplevel = 1;
constexpr std::uint32_t k_op_xdg_surface_configure = 0;
constexpr std::uint32_t k_op_xdg_surface_ack_configure = 4;
constexpr std::uint32_t k_op_toplevel_configure = 0;
constexpr std::uint32_t k_op_toplevel_set_minimized = 13; // xdg-shell xdg_toplevel request order
constexpr std::uint32_t k_op_callback_done = 0;
// WL-POINTER (wayland.xml and cursor-shape-v1.xml, request order read from the installed XML):
constexpr std::uint32_t k_op_seat_get_pointer = 0;
constexpr std::uint32_t k_op_seat_capabilities = 0; // event
constexpr std::uint32_t k_capability_pointer = 1;   // wl_seat.capability enum
constexpr std::uint32_t k_capability_keyboard = 2;  // wl_seat.capability enum
constexpr std::uint32_t k_op_seat_get_keyboard = 1;
constexpr std::uint32_t k_op_pointer_set_cursor = 0;
constexpr std::uint32_t k_op_pointer_enter = 0; // wl_pointer.enter event
constexpr std::uint32_t k_op_manager_get_pointer = 1;
constexpr std::uint32_t k_op_device_set_shape = 1;
constexpr std::uint32_t k_op_shm_format = 0;
// wl_display.error code 1 is invalid_method (wayland.xml, wl_display enum error).
constexpr std::uint32_t k_error_invalid_method = 1;
constexpr std::uint32_t k_error_invalid_scale = 0; // wayland.xml wl_surface.error, invalid_scale
constexpr std::uint32_t k_global_name = 1;
constexpr std::uint32_t k_global_version = 4;
// wl_shm format codes (wayland.xml, wl_shm enum format).
constexpr std::uint32_t k_format_argb8888 = 0;
constexpr std::uint32_t k_format_xrgb8888 = 1;
constexpr std::size_t k_fd_slots = 4;
// Ceiling of one blocking send to the client, so a client that stopped reading cannot hang the
// fake's thread forever.
constexpr long k_send_timeout_ms = 1000;
// Poll ceiling of the worker loop: the stop flag is looked at at least this often.
constexpr int k_poll_ceiling_ms = 20;
constexpr int k_stall_tick_ms = 5;
constexpr std::int32_t k_resize_width = 320;
constexpr std::int32_t k_resize_height = 240;

// Object kinds the fake knows. Anything else is kind `other` and its requests are unknown.
enum class object_kind : std::uint8_t {
    display,
    registry,
    compositor,
    surface,
    callback,
    shm,
    shm_pool,
    buffer,
    wm_base,
    xdg_surface,
    toplevel,
    seat,
    pointer,
    keyboard,
    cursor_manager,
    cursor_device,
    other
};

struct object_entry {
    std::uint32_t id = 0;
    object_kind kind = object_kind::other;
    std::string iface;
    std::uint32_t parent = 0; // pool of a buffer, surface of an xdg_surface
};

struct pool_entry {
    void *map = nullptr;
    std::size_t size = 0;
};

struct buffer_entry {
    std::uint32_t pool = 0;
    std::int32_t offset = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::int32_t stride = 0;
    std::uint32_t format = 0;
};

// Request names per interface, index = opcode, from the installed XML (names only for the log).
const std::map<std::string, std::vector<std::string>> &request_names() {
    static const std::map<std::string, std::vector<std::string>> names{
        {"wl_display", {"sync", "get_registry"}},
        {"wl_registry", {"bind"}},
        {"wl_compositor", {"create_surface", "create_region", "release"}},
        {"wl_surface",
         {"destroy", "attach", "damage", "frame", "set_opaque_region", "set_input_region", "commit",
          "set_buffer_transform", "set_buffer_scale", "damage_buffer", "offset", "get_release"}},
        {"wl_shm", {"create_pool", "release"}},
        {"wl_shm_pool", {"create_buffer", "destroy", "resize"}},
        {"wl_buffer", {"destroy"}},
        {"xdg_wm_base", {"destroy", "create_positioner", "get_xdg_surface", "pong"}},
        {"xdg_surface",
         {"destroy", "get_toplevel", "get_popup", "set_window_geometry", "ack_configure"}},
        {"xdg_toplevel",
         {"destroy", "set_parent", "set_title", "set_app_id", "show_window_menu", "move", "resize",
          "set_max_size", "set_min_size", "set_maximized", "unset_maximized", "set_fullscreen",
          "unset_fullscreen", "set_minimized"}},
    };
    return names;
}

std::string request_label(const std::string &iface, std::uint32_t opcode) {
    const auto found = request_names().find(iface);
    if (found != request_names().end() && opcode < found->second.size()) {
        return iface + "." + found->second[opcode];
    }
    return iface + ".op" + std::to_string(opcode);
}

void put_u32(std::string &out, std::uint32_t value) {
    out.append(reinterpret_cast<const char *>(&value), sizeof value);
}

void put_string(std::string &out, const std::string &text) {
    put_u32(out, static_cast<std::uint32_t>(text.size() + 1));
    out.append(text);
    out.push_back('\0');
    while (out.size() % 4 != 0) {
        out.push_back('\0');
    }
}

std::string make_event(std::uint32_t object, std::uint32_t opcode, const std::string &payload) {
    std::string message;
    const auto size = static_cast<std::uint32_t>(8 + payload.size());
    put_u32(message, object);
    put_u32(message, (size << 16) | opcode);
    message.append(payload);
    return message;
}

std::uint32_t read_u32(const std::string &bytes, std::size_t offset) {
    std::uint32_t value = 0;
    std::memcpy(&value, bytes.data() + offset, sizeof value);
    return value;
}

std::int32_t read_i32(const std::string &bytes, std::size_t offset) {
    return static_cast<std::int32_t>(read_u32(bytes, offset));
}

// Reads a wire string at offset; returns false when the body is too short for it.
bool read_string(const std::string &body, std::size_t &offset, std::string &text) {
    if (offset + 4 > body.size()) {
        return false;
    }
    const std::uint32_t length = read_u32(body, offset);
    offset += 4;
    if (length == 0) {
        text.clear();
        return true;
    }
    const std::size_t padded = (length + 3U) & ~std::size_t{3};
    if (offset + padded > body.size()) {
        return false;
    }
    text.assign(body.data() + offset, length - 1);
    offset += padded;
    return true;
}

// Takes the next file descriptor received in order, or -1 when none is waiting.
int take_fd(std::deque<int> &fds) {
    if (fds.empty()) {
        return -1;
    }
    const int fd = fds.front();
    fds.pop_front();
    return fd;
}

// The pixel the client wrote at the centre of a buffer, read from the pool's mapping. False when
// the buffer does not fit inside its pool (the fake then reports no pixel, never a guessed one).
bool centre_pixel(const pool_entry &pool, const buffer_entry &buffer, std::uint32_t &value) {
    if (pool.map == nullptr || buffer.width <= 0 || buffer.height <= 0 || buffer.stride <= 0) {
        return false;
    }
    const std::size_t x = static_cast<std::size_t>(buffer.width / 2);
    const std::size_t y = static_cast<std::size_t>(buffer.height / 2);
    const std::size_t offset = static_cast<std::size_t>(buffer.offset) +
                               y * static_cast<std::size_t>(buffer.stride) + x * 4U;
    if (offset + sizeof value > pool.size) {
        return false;
    }
    std::memcpy(&value, static_cast<const char *>(pool.map) + offset, sizeof value);
    return true;
}

} // namespace

struct fake_compositor::impl {
    int fd = -1;
    fake_config config;
    std::atomic<bool> stop{false};

    mutable std::mutex mutex;
    bool stalled = false;
    fake_counts counts;
    std::vector<std::uint32_t> held;     // callback ids the policy keeps pending
    std::vector<std::uint32_t> deferred; // callback ids answered at the next commit (E4 red form)

    std::vector<object_entry> objects;
    std::map<std::uint32_t, pool_entry> pools;
    std::map<std::uint32_t, buffer_entry> buffers;
    std::uint32_t attached_buffer = 0; // surface's pending buffer (0 = none)
    std::uint32_t last_toplevel = 0;
    std::uint32_t last_xdg_surface = 0;
    std::uint32_t next_serial = 1;

    std::string rx;
    std::deque<int> fds; // file descriptors received with SCM_RIGHTS, in arrival order
    std::thread worker;

    const object_entry *find(std::uint32_t id) const {
        for (const object_entry &entry : objects) {
            if (entry.id == id) {
                return &entry;
            }
        }
        return nullptr;
    }

    // Replaces an entry with the same id: an id is reused after its delete_id (GL-40 check: a
    // reused id must classify by its new kind, never by the first one).
    void remember(std::uint32_t id, object_kind kind, const std::string &iface,
                  std::uint32_t parent = 0) {
        for (auto it = objects.begin(); it != objects.end(); ++it) {
            if (it->id == id) {
                objects.erase(it);
                break;
            }
        }
        objects.push_back(object_entry{id, kind, iface, parent});
    }

    // Sends all of `bytes`, or marks the connection closed when it cannot. Caller holds mutex.
    void send_locked(const std::string &bytes) {
        if (fd < 0) {
            return;
        }
        std::size_t sent = 0;
        while (sent < bytes.size()) {
            const ssize_t n =
                ::send(fd, bytes.data() + sent, bytes.size() - sent, MSG_NOSIGNAL | MSG_DONTWAIT);
            if (n >= 0) {
                sent += static_cast<std::size_t>(n);
                continue;
            }
            if (errno == EINTR) {
                continue;
            }
            if (errno != EAGAIN) {
                close_locked();
                return;
            }
            // The client is not draining: wait for room, with a fixed ceiling, then give up.
            pollfd room{.fd = fd, .events = POLLOUT, .revents = 0};
            if (::poll(&room, 1, k_send_timeout_ms) <= 0) {
                close_locked();
                return;
            }
        }
    }

    void close_locked() {
        if (fd >= 0) {
            ::shutdown(fd, SHUT_RDWR);
            ::close(fd);
            fd = -1;
        }
        counts.connection_closed = true;
    }

    void send_done_locked(std::uint32_t callback) {
        std::string payload;
        put_u32(payload, config.done_data);
        std::string deletion;
        put_u32(deletion, callback);
        // done and delete_id leave in ONE send: the client reads both in the same batch, so
        // the proxy is freed by the delete_id before the case looks at it (no leftover proxy).
        std::string both = make_event(callback, k_op_callback_done, payload);
        both += make_event(k_display_id, k_op_display_delete_id, deletion);
        send_locked(both);
        ++counts.done_sent;
        ++counts.delete_id_sent;
    }

    void send_error_locked(std::uint32_t object) {
        send_error_code_locked(object, k_error_invalid_method,
                               "fake compositor: refused the request");
    }

    void send_error_code_locked(std::uint32_t object, std::uint32_t code, const char *message) {
        std::string payload;
        put_u32(payload, object);
        put_u32(payload, code);
        put_string(payload, message);
        send_locked(make_event(k_display_id, k_op_display_error, payload));
        ++counts.error_sent;
    }

    void handle_frame_locked(std::uint32_t callback, std::uint32_t surface) {
        ++counts.frame;
        counts.last_frame_callback_id = callback;
        counts.surface_id = surface;
        switch (config.frames) {
        case frame_policy::answer_done:
            send_done_locked(callback);
            break;
        case frame_policy::hold:
            held.push_back(callback);
            counts.held_at_last_frame = held.size();
            if (held.size() > counts.held_max) {
                counts.held_max = held.size();
            }
            break;
        case frame_policy::answer_error_keep_open:
            send_error_locked(surface);
            break;
        case frame_policy::error_then_close:
            send_error_locked(surface);
            close_locked();
            break;
        case frame_policy::close_connection:
            close_locked();
            break;
        case frame_policy::answer_after_commit:
            deferred.push_back(callback);
            break;
        }
    }

    // ------------------------------------------------ globals and binds (R2)

    void announce_globals_locked(std::uint32_t registry) {
        std::uint32_t name = k_global_name;
        announce_one_locked(registry, name++, "wl_compositor");
        if (config.shm) {
            announce_one_locked(registry, name++, "wl_shm");
        }
        if (config.xdg) {
            announce_one_locked(registry, name++, "xdg_wm_base");
        }
        if (config.seat) {
            announce_one_locked(registry, name++, "wl_seat");
        }
        if (config.cursor_shape) {
            announce_one_locked(registry, name, "wp_cursor_shape_manager_v1");
        }
    }

    void announce_one_locked(std::uint32_t registry, std::uint32_t name,
                             const std::string &interface) {
        std::string payload;
        put_u32(payload, name);
        put_string(payload, interface);
        put_u32(payload, k_global_version);
        send_locked(make_event(registry, k_op_registry_global, payload));
    }

    // The formats a wl_shm announces on bind: ARGB8888 and XRGB8888, in that order.
    void send_shm_formats_locked(std::uint32_t shm) {
        std::string argb;
        put_u32(argb, k_format_argb8888);
        std::string xrgb;
        put_u32(xrgb, k_format_xrgb8888);
        send_locked(make_event(shm, k_op_shm_format, argb) +
                    make_event(shm, k_op_shm_format, xrgb));
    }

    void bind_locked(const std::string &body) {
        std::size_t offset = 4; // the global name
        std::string interface;
        if (body.size() < 4 || !read_string(body, offset, interface) || offset + 8 > body.size()) {
            counts.malformed = true;
            return;
        }
        const std::uint32_t new_id = read_u32(body, offset + 4); // version, then new_id
        ++counts.bind;
        if (interface == "wl_compositor") {
            remember(new_id, object_kind::compositor, "wl_compositor");
        } else if (interface == "wl_shm" && config.shm) {
            remember(new_id, object_kind::shm, "wl_shm");
            send_shm_formats_locked(new_id);
        } else if (interface == "xdg_wm_base" && config.xdg) {
            remember(new_id, object_kind::wm_base, "xdg_wm_base");
        } else if (interface == "wl_seat" && config.seat) {
            remember(new_id, object_kind::seat, "wl_seat");
            std::string capabilities;
            put_u32(capabilities,
                    k_capability_pointer | (config.keyboard ? k_capability_keyboard : 0U));
            send_locked(make_event(new_id, k_op_seat_capabilities, capabilities));
        } else if (interface == "wp_cursor_shape_manager_v1" && config.cursor_shape) {
            remember(new_id, object_kind::cursor_manager, "wp_cursor_shape_manager_v1");
        } else {
            remember(new_id, object_kind::other, interface);
        }
    }

    // ------------------------------------------------ surfaces, buffers, pools (R2)

    void create_pool_locked(const std::string &body) {
        const int pool_fd = take_fd(fds);
        if (body.size() < 8 || pool_fd < 0) {
            counts.malformed = true;
            return;
        }
        const std::uint32_t pool_id = read_u32(body, 0);
        const std::int32_t size = read_i32(body, 4);
        pool_entry pool;
        pool.size = size > 0 ? static_cast<std::size_t>(size) : 0;
        if (pool.size > 0) {
            void *map = ::mmap(nullptr, pool.size, PROT_READ, MAP_SHARED, pool_fd, 0);
            if (map != MAP_FAILED) {
                pool.map = map;
            }
        }
        ::close(pool_fd);
        pools[pool_id] = pool;
        remember(pool_id, object_kind::shm_pool, "wl_shm_pool");
        ++counts.shm_pool_created;
    }

    void create_buffer_locked(std::uint32_t pool_id, const std::string &body) {
        if (body.size() < 24) {
            counts.malformed = true;
            return;
        }
        buffer_entry buffer;
        const std::uint32_t buffer_id = read_u32(body, 0);
        buffer.pool = pool_id;
        buffer.offset = read_i32(body, 4);
        buffer.width = read_i32(body, 8);
        buffer.height = read_i32(body, 12);
        buffer.stride = read_i32(body, 16);
        buffer.format = read_u32(body, 20);
        buffers[buffer_id] = buffer;
        remember(buffer_id, object_kind::buffer, "wl_buffer", pool_id);
        ++counts.buffer_created;
    }

    void commit_locked(std::uint32_t surface) {
        ++counts.commit;
        for (const std::uint32_t callback : deferred) {
            send_done_locked(callback);
        }
        deferred.clear();
        if (attached_buffer == 0) {
            // The commit policy speaks only to a commit that carries a buffer (D-WP1-0183).
            return;
        }
        ++counts.commit_with_buffer;
        commit_record record;
        const auto found = buffers.find(attached_buffer);
        if (found != buffers.end()) {
            record.width = found->second.width;
            record.height = found->second.height;
        }
        record.acked_serial = counts.last_ack_serial;
        record.configure_serial = counts.last_configure_serial;
        counts.buffer_commits.push_back(record);
        record_pixel_locked(attached_buffer);
        const std::uint32_t released = attached_buffer;
        if (config.release_buffers) {
            send_locked(make_event(released, k_op_buffer_release, std::string{}));
            ++counts.buffer_release_sent;
        }
        apply_commit_policy_locked(surface);
        maybe_resize_locked();
    }

    void record_pixel_locked(std::uint32_t buffer_id) {
        const auto found = buffers.find(buffer_id);
        if (found == buffers.end()) {
            return;
        }
        const auto pool = pools.find(found->second.pool);
        if (pool == pools.end()) {
            return;
        }
        std::uint32_t value = 0;
        if (!centre_pixel(pool->second, found->second, value)) {
            return;
        }
        counts.pixel_valid = true;
        counts.pixel_value = value;
        counts.pixel_format = found->second.format;
        counts.buffer_width = found->second.width;
        counts.buffer_height = found->second.height;
    }

    void apply_commit_policy_locked(std::uint32_t surface) {
        switch (config.on_commit) {
        case commit_policy::none:
            break;
        case commit_policy::error_keep_open:
            send_error_locked(surface);
            break;
        case commit_policy::close_connection:
            close_locked();
            break;
        }
    }

    // ------------------------------------------------ xdg-shell (R2)

    // The configure pair that the client must ack before it commits a buffer: the toplevel's
    // size first, then the surface's serial (xdg-shell.xml, xdg_surface.configure).
    void send_configure_locked(std::int32_t width, std::int32_t height) {
        if (last_toplevel == 0 || last_xdg_surface == 0) {
            return;
        }
        std::string toplevel_payload;
        put_u32(toplevel_payload, static_cast<std::uint32_t>(width));
        put_u32(toplevel_payload, static_cast<std::uint32_t>(height));
        put_u32(toplevel_payload, 0); // states: an empty array
        std::string surface_payload;
        const std::uint32_t serial = next_serial++;
        put_u32(surface_payload, serial);
        send_locked(make_event(last_toplevel, k_op_toplevel_configure, toplevel_payload) +
                    make_event(last_xdg_surface, k_op_xdg_surface_configure, surface_payload));
        counts.last_configure_serial = serial;
        ++counts.configure_sent;
    }

    void maybe_resize_locked() {
        if (config.resize_after_commits != 0 &&
            counts.commit_with_buffer == config.resize_after_commits) {
            send_configure_locked(k_resize_width, k_resize_height);
        }
    }

    void get_toplevel_locked(std::uint32_t toplevel) {
        remember(toplevel, object_kind::toplevel, "xdg_toplevel");
        last_toplevel = toplevel;
        send_configure_locked(0, 0);
    }

    // ------------------------------------------------ dispatch

    void dispatch_display_locked(std::uint32_t opcode, const std::string &body) {
        if (opcode == k_op_display_sync) {
            // wl_display.sync(callback): answered at once, so libwayland roundtrips finish.
            if (body.size() < 4) {
                counts.malformed = true;
                return;
            }
            const std::uint32_t callback = read_u32(body, 0);
            remember(callback, object_kind::callback, "wl_callback");
            send_done_locked(callback);
            return;
        }
        if (opcode == k_op_display_get_registry) {
            if (body.size() < 4) {
                counts.malformed = true;
                return;
            }
            const std::uint32_t registry = read_u32(body, 0);
            ++counts.get_registry;
            remember(registry, object_kind::registry, "wl_registry");
            announce_globals_locked(registry);
            return;
        }
        note_unknown_locked("wl_display", opcode);
    }

    void note_unknown_locked(const std::string &iface, std::uint32_t opcode) {
        ++counts.other;
        counts.unknown.push_back(request_label(iface, opcode));
    }

    void dispatch_surface_locked(std::uint32_t object, std::uint32_t opcode,
                                 const std::string &body) {
        if (opcode == k_op_surface_frame) {
            if (body.size() < 4) {
                counts.malformed = true;
                return;
            }
            const std::uint32_t callback = read_u32(body, 0);
            remember(callback, object_kind::callback, "wl_callback");
            handle_frame_locked(callback, object);
            return;
        }
        if (opcode == k_op_surface_damage) {
            ++counts.damage;
            return;
        }
        if (opcode == k_op_surface_damage_buffer) {
            ++counts.damage_buffer;
            return;
        }
        if (opcode == k_op_surface_set_buffer_scale) {
            // wayland.xml: a scale not greater than 0 raises invalid_scale on the surface (F6).
            const std::int32_t scale =
                body.size() >= 4 ? static_cast<std::int32_t>(read_u32(body, 0)) : 0;
            if (scale < 1) {
                send_error_code_locked(object, k_error_invalid_scale,
                                       "fake compositor: buffer scale below 1");
                return;
            }
            ++counts.other;
            return;
        }
        if (opcode == k_op_surface_attach) {
            ++counts.attach;
            attached_buffer = body.size() >= 4 ? read_u32(body, 0) : 0;
            return;
        }
        if (opcode == k_op_surface_commit) {
            commit_locked(object);
            return;
        }
        if (opcode == 0 || opcode == 4 || opcode == 5 || opcode == 7 || opcode == 10 ||
            opcode == 11) {
            ++counts.other; // destroy and the region, transform, scale and offset setters: no
                            // effect here
            return;
        }
        note_unknown_locked("wl_surface", opcode);
    }

    void dispatch_xdg_locked(object_kind kind, std::uint32_t object, std::uint32_t opcode,
                             const std::string &body, const std::string &iface) {
        if (kind == object_kind::wm_base) {
            if (opcode == k_op_wm_base_get_xdg_surface && body.size() >= 8) {
                const std::uint32_t xdg_surface = read_u32(body, 0);
                const std::uint32_t surface = read_u32(body, 4);
                remember(xdg_surface, object_kind::xdg_surface, "xdg_surface", surface);
                last_xdg_surface = xdg_surface;
                return;
            }
            if (opcode == k_op_wm_base_pong || opcode == 0 || opcode == 1) {
                ++counts.other;
                return;
            }
        }
        if (kind == object_kind::xdg_surface) {
            if (opcode == k_op_xdg_surface_get_toplevel && body.size() >= 4) {
                get_toplevel_locked(read_u32(body, 0));
                return;
            }
            if (opcode == k_op_xdg_surface_ack_configure && body.size() >= 4) {
                ++counts.ack_configure;
                counts.last_ack_serial = read_u32(body, 0);
                return;
            }
            if (opcode == 0 || opcode == 2 || opcode == 3) {
                ++counts.other;
                return;
            }
        }
        if (kind == object_kind::toplevel && opcode == k_op_toplevel_set_minimized &&
            config.hold_on_minimize) {
            config.frames = frame_policy::hold; // the frame policy of a minimized window
        }
        if (kind == object_kind::toplevel && opcode != k_op_toplevel_configure) {
            ++counts.other; // title, app id, sizes and states: recorded by the request log only
            return;
        }
        (void)object;
        note_unknown_locked(iface, opcode);
    }

    void dispatch_object_locked(const object_entry &entry, std::uint32_t opcode,
                                const std::string &body) {
        switch (entry.kind) {
        case object_kind::display:
            dispatch_display_locked(opcode, body);
            return;
        case object_kind::registry:
            if (opcode == k_op_registry_bind) {
                bind_locked(body);
                return;
            }
            break;
        case object_kind::compositor:
            if (opcode == k_op_compositor_create_surface && body.size() >= 4) {
                const std::uint32_t surface = read_u32(body, 0);
                ++counts.create_surface;
                counts.surface_id = surface;
                remember(surface, object_kind::surface, "wl_surface");
                return;
            }
            break;
        case object_kind::surface:
            dispatch_surface_locked(entry.id, opcode, body);
            return;
        case object_kind::seat:
            if (opcode == k_op_seat_get_pointer && body.size() >= 4) {
                remember(read_u32(body, 0), object_kind::pointer, "wl_pointer");
                ++counts.pointer_created;
                return;
            }
            if (opcode == k_op_seat_get_keyboard && body.size() >= 4) {
                remember(read_u32(body, 0), object_kind::keyboard, "wl_keyboard");
                ++counts.keyboard_created;
                return;
            }
            break;
        case object_kind::pointer:
            if (opcode == k_op_pointer_set_cursor && body.size() >= 4) {
                counts.set_cursor_serials.push_back(read_u32(body, 0));
                return;
            }
            break;
        case object_kind::cursor_manager:
            if (opcode == k_op_manager_get_pointer && body.size() >= 4) {
                remember(read_u32(body, 0), object_kind::cursor_device,
                         "wp_cursor_shape_device_v1");
                ++counts.cursor_device_created;
                return;
            }
            break;
        case object_kind::cursor_device:
            if (opcode == k_op_device_set_shape && body.size() >= 8) {
                counts.set_shape_serials.push_back(read_u32(body, 0));
                counts.set_shape_values.push_back(read_u32(body, 4));
                return;
            }
            break;
        case object_kind::shm:
            if (opcode == k_op_shm_create_pool) {
                create_pool_locked(body);
                return;
            }
            break;
        case object_kind::shm_pool:
            if (opcode == k_op_pool_create_buffer) {
                create_buffer_locked(entry.id, body);
                return;
            }
            if (opcode == 1 || opcode == 2) {
                ++counts.other; // destroy, resize: no effect here
                return;
            }
            break;
        case object_kind::buffer:
            if (opcode == 0) {
                ++counts.other; // wl_buffer.destroy
                return;
            }
            break;
        case object_kind::wm_base:
        case object_kind::xdg_surface:
        case object_kind::toplevel:
            dispatch_xdg_locked(entry.kind, entry.id, opcode, body, entry.iface);
            return;
        case object_kind::callback:
        case object_kind::keyboard: // WL-KEYBOARD: its requests are counted as unknown, as before
        case object_kind::other:
            break;
        }
        note_unknown_locked(entry.iface, opcode);
    }

    void handle_message_locked(std::uint32_t object, std::uint32_t opcode,
                               const std::string &body) {
        ++counts.messages;
        const object_entry *entry = find(object);
        if (entry == nullptr) {
            ++counts.other;
            counts.unknown.push_back("object#" + std::to_string(object) + ".op" +
                                     std::to_string(opcode));
            return;
        }
        counts.requests.push_back(request_label(entry->iface, opcode));
        const object_entry copy = *entry; // the dispatch may add entries; keep this one's fields
        dispatch_object_locked(copy, opcode, body);
    }

    // Parses every complete message in rx. Caller holds mutex.
    void parse_locked() {
        while (rx.size() >= 8 && fd >= 0) {
            const std::uint32_t object = read_u32(rx, 0);
            const std::uint32_t word = read_u32(rx, 4);
            const std::uint32_t opcode = word & 0xffffU;
            const std::uint32_t size = word >> 16;
            if (size < 8 || size % 4 != 0) {
                counts.malformed = true;
                rx.clear();
                return;
            }
            if (rx.size() < size) {
                return; // the rest of the message has not arrived yet
            }
            const std::string body = rx.substr(8, size - 8);
            rx.erase(0, size);
            handle_message_locked(object, opcode, body);
            if (fd < 0) {
                return;
            }
        }
    }

    // One recvmsg() that keeps the SCM_RIGHTS descriptors in arrival order, queued for create_pool.
    // Returns the bytes read, 0 at end of stream, or -1 on error (errno set).
    ssize_t receive_into(int current_fd, char *buffer, std::size_t capacity,
                         std::vector<int> &received) {
        alignas(cmsghdr) char control[CMSG_SPACE(sizeof(int) * k_fd_slots)] = {};
        iovec io{buffer, capacity};
        msghdr msg{};
        msg.msg_iov = &io;
        msg.msg_iovlen = 1;
        msg.msg_control = control;
        msg.msg_controllen = sizeof control;
        const ssize_t n = ::recvmsg(current_fd, &msg, MSG_DONTWAIT | MSG_CMSG_CLOEXEC);
        for (cmsghdr *cmsg = CMSG_FIRSTHDR(&msg); n >= 0 && cmsg != nullptr;
             cmsg = CMSG_NXTHDR(&msg, cmsg)) {
            if (cmsg->cmsg_level == SOL_SOCKET && cmsg->cmsg_type == SCM_RIGHTS) {
                const std::size_t count = (cmsg->cmsg_len - CMSG_LEN(0)) / sizeof(int);
                for (std::size_t i = 0; i < count; ++i) {
                    int one = -1;
                    std::memcpy(&one, CMSG_DATA(cmsg) + i * sizeof(int), sizeof one);
                    received.push_back(one);
                }
            }
        }
        return n;
    }

    void run() {
        while (!stop.load()) {
            bool stalled_now = false;
            {
                const std::lock_guard lock(mutex);
                stalled_now = stalled;
            }
            if (stalled_now) {
                ::poll(nullptr, 0, k_stall_tick_ms);
                continue;
            }
            int current_fd = -1;
            {
                const std::lock_guard lock(mutex);
                current_fd = fd;
            }
            if (current_fd < 0) {
                return;
            }
            pollfd watched{.fd = current_fd, .events = POLLIN, .revents = 0};
            const int ready = ::poll(&watched, 1, k_poll_ceiling_ms);
            if (ready <= 0) {
                continue;
            }
            char buffer[4096];
            std::vector<int> received;
            const ssize_t n = receive_into(current_fd, buffer, sizeof buffer, received);
            if (n < 0) {
                if (errno == EAGAIN || errno == EINTR) {
                    continue;
                }
                const std::lock_guard lock(mutex);
                close_locked();
                return;
            }
            if (n == 0) {
                const std::lock_guard lock(mutex);
                close_locked();
                return;
            }
            const std::lock_guard lock(mutex);
            for (const int one : received) {
                fds.push_back(one);
            }
            rx.append(buffer, static_cast<std::size_t>(n));
            parse_locked();
        }
    }

    ~impl() {
        for (const int one : fds) {
            ::close(one);
        }
        for (const auto &[id, pool] : pools) {
            (void)id;
            if (pool.map != nullptr) {
                ::munmap(pool.map, pool.size);
            }
        }
    }
};

fake_compositor::fake_compositor(int server_fd, fake_config config) noexcept
    : impl_(std::make_unique<impl>()) {
    impl_->fd = server_fd;
    impl_->config = config;
    impl_->objects.push_back(object_entry{k_display_id, object_kind::display, "wl_display", 0});
    impl_->worker = std::thread([raw = impl_.get()] { raw->run(); });
}

fake_compositor::~fake_compositor() {
    impl_->stop.store(true);
    if (impl_->worker.joinable()) {
        impl_->worker.join();
    }
    const std::lock_guard lock(impl_->mutex);
    impl_->close_locked();
}

void fake_compositor::stall_reads(bool stalled) noexcept {
    const std::lock_guard lock(impl_->mutex);
    impl_->stalled = stalled;
}

void fake_compositor::release_held() noexcept {
    const std::lock_guard lock(impl_->mutex);
    for (const std::uint32_t callback : impl_->held) {
        impl_->send_done_locked(callback);
    }
    impl_->held.clear();
    impl_->counts.held_at_last_frame = 0;
}

void fake_compositor::send_pointer_enter(std::uint32_t serial) noexcept {
    const std::lock_guard lock(impl_->mutex);
    for (const object_entry &entry : impl_->objects) {
        if (entry.kind != object_kind::pointer) {
            continue;
        }
        std::string payload;
        put_u32(payload, serial);
        put_u32(payload, impl_->counts.surface_id);
        put_u32(payload, 0); // surface x, 24.8 fixed
        put_u32(payload, 0); // surface y, 24.8 fixed
        impl_->send_locked(make_event(entry.id, k_op_pointer_enter, payload));
        return;
    }
}

void fake_compositor::set_frames(frame_policy policy) noexcept {
    const std::lock_guard lock(impl_->mutex);
    impl_->config.frames = policy;
}

fake_counts fake_compositor::counts() const noexcept {
    const std::lock_guard lock(impl_->mutex);
    fake_counts snapshot = impl_->counts;
    snapshot.held_now = impl_->held.size();
    return snapshot;
}

} // namespace wl_fake
