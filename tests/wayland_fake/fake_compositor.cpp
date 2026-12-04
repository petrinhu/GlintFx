// SPDX-License-Identifier: AGPL-3.0-or-later
#include "wayland_fake/fake_compositor.hpp"

#include <atomic>
#include <cerrno>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

// Wire format (wayland.xml, the wire protocol section): every message is a header of two 32-bit
// words, the object id, then (size << 16 | opcode), followed by the arguments. Integers and
// object ids are 32-bit, a string is a 32-bit length (counting the terminating NUL) followed by
// the bytes padded to a multiple of four. The byte order is the host's, both ends being local.
//
// Opcodes used here, read from wayland.xml (not from memory):
//   wl_display:    events error=0, delete_id=1; requests sync=0, get_registry=1
//   wl_registry:   event global=0; request bind=0
//   wl_compositor: request create_surface=0
//   wl_surface:    request damage=2, frame=3
//   wl_callback:   event done=0
namespace wl_fake {
namespace {

constexpr std::uint32_t k_display_id = 1;
constexpr std::uint32_t k_op_display_error = 0;
constexpr std::uint32_t k_op_display_delete_id = 1;
constexpr std::uint32_t k_op_display_get_registry = 1;
constexpr std::uint32_t k_op_registry_global = 0;
constexpr std::uint32_t k_op_registry_bind = 0;
constexpr std::uint32_t k_op_compositor_create_surface = 0;
constexpr std::uint32_t k_op_surface_damage = 2;
constexpr std::uint32_t k_op_surface_frame = 3;
constexpr std::uint32_t k_op_callback_done = 0;
// wl_display.error code 1 is invalid_method (wayland.xml, wl_display enum error).
constexpr std::uint32_t k_error_invalid_method = 1;
constexpr std::uint32_t k_global_name = 1;
constexpr std::uint32_t k_global_version = 4;
// Ceiling of one blocking send to the client, so a client that stopped reading cannot hang the
// fake's thread forever.
constexpr long k_send_timeout_ms = 1000;
// Poll ceiling of the worker loop: the stop flag is looked at at least this often.
constexpr int k_poll_ceiling_ms = 20;
constexpr int k_stall_tick_ms = 5;

enum class object_kind : std::uint8_t { registry, compositor, surface, callback, other };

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

} // namespace

struct fake_compositor::impl {
    int fd = -1;
    fake_config config;
    std::atomic<bool> stop{false};

    mutable std::mutex mutex;
    bool stalled = false;
    fake_counts counts;
    std::vector<std::uint32_t> held; // callback ids the policy keeps pending

    std::vector<std::pair<std::uint32_t, object_kind>> objects;

    std::string rx;
    std::thread worker;

    object_kind kind_of(std::uint32_t id) const {
        for (const auto &[object, kind] : objects) {
            if (object == id) {
                return kind;
            }
        }
        return object_kind::other;
    }

    void remember(std::uint32_t id, object_kind kind) { objects.emplace_back(id, kind); }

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
        std::string payload;
        put_u32(payload, object);
        put_u32(payload, k_error_invalid_method);
        put_string(payload, "fake compositor: refused the request");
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
        }
    }

    void handle_message_locked(std::uint32_t object, std::uint32_t opcode,
                               const std::string &body) {
        ++counts.messages;
        if (object == k_display_id && opcode == k_op_display_get_registry) {
            if (body.size() < 4) {
                counts.malformed = true;
                return;
            }
            const std::uint32_t registry = read_u32(body, 0);
            ++counts.get_registry;
            remember(registry, object_kind::registry);
            std::string payload;
            put_u32(payload, k_global_name);
            put_string(payload, "wl_compositor");
            put_u32(payload, k_global_version);
            send_locked(make_event(registry, k_op_registry_global, payload));
            return;
        }
        const object_kind kind = kind_of(object);
        if (kind == object_kind::registry && opcode == k_op_registry_bind) {
            std::size_t offset = 4; // the global name
            std::string interface;
            if (body.size() < 4 || !read_string(body, offset, interface)) {
                counts.malformed = true;
                return;
            }
            if (offset + 8 > body.size()) {
                counts.malformed = true;
                return;
            }
            const std::uint32_t new_id = read_u32(body, offset + 4); // version, then new_id
            ++counts.bind;
            if (interface == "wl_compositor") {
                remember(new_id, object_kind::compositor);
            } else {
                remember(new_id, object_kind::other);
            }
            return;
        }
        if (kind == object_kind::compositor && opcode == k_op_compositor_create_surface) {
            if (body.size() < 4) {
                counts.malformed = true;
                return;
            }
            const std::uint32_t surface = read_u32(body, 0);
            ++counts.create_surface;
            counts.surface_id = surface;
            remember(surface, object_kind::surface);
            return;
        }
        if (kind == object_kind::surface && opcode == k_op_surface_frame) {
            if (body.size() < 4) {
                counts.malformed = true;
                return;
            }
            const std::uint32_t callback = read_u32(body, 0);
            remember(callback, object_kind::callback);
            handle_frame_locked(callback, object);
            return;
        }
        if (kind == object_kind::surface && opcode == k_op_surface_damage) {
            ++counts.damage;
            return;
        }
        ++counts.other;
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
            const ssize_t n = ::recv(current_fd, buffer, sizeof buffer, MSG_DONTWAIT);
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
            rx.append(buffer, static_cast<std::size_t>(n));
            parse_locked();
        }
    }
};

fake_compositor::fake_compositor(int server_fd, fake_config config) noexcept
    : impl_(std::make_unique<impl>()) {
    impl_->fd = server_fd;
    impl_->config = config;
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

fake_counts fake_compositor::counts() const noexcept {
    const std::lock_guard lock(impl_->mutex);
    return impl_->counts;
}

} // namespace wl_fake
