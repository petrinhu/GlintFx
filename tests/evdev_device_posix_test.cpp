// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/evdev_device_posix.hpp"
#include "platform/input/evdev_read_pump.hpp"

// evdev_device_posix_test.cpp - GP-EVDEV-HOSTIL, the POSIX half. It never opens a device: the
// only file opened is /proc/self/status (read-only, not a device), and the reads come from
// a pipe() the test creates (GL-09). Expected flags come from <fcntl.h>, not from the
// implementation (GL-29).

namespace {

void put_le(std::vector<std::byte> &out, std::size_t offset, std::uint64_t value, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        out[offset + i] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
    }
}

// One 24-byte struct input_event (64-bit Linux, little-endian), encoded by the test.
std::vector<std::byte> record(std::uint16_t type, std::uint16_t code, std::int32_t value) {
    std::vector<std::byte> out(24);
    put_le(out, 0, 0, 8);
    put_le(out, 8, 0, 8);
    put_le(out, 16, type, 2);
    put_le(out, 18, code, 2);
    put_le(out, 20, static_cast<std::uint32_t>(value), 4);
    return out;
}

// Flag helpers: the fcntl masks are bit sets, so the test does its bit work in unsigned values.
bool has_bit(int value, int bit) {
    return (static_cast<unsigned>(value) & static_cast<unsigned>(bit)) != 0U;
}

int with_bit(int value, int bit) {
    return static_cast<int>(static_cast<unsigned>(value) | static_cast<unsigned>(bit));
}

// Write end and read end of a pipe, closed on scope exit (never leaked).
struct pipe_pair {
    int rd = -1;
    int wr = -1;
    pipe_pair() {
        int fds[2] = {-1, -1};
        if (::pipe(fds) == 0) {
            rd = fds[0];
            wr = fds[1];
        }
        if (rd >= 0) {
            ::fcntl(rd, F_SETFL, with_bit(::fcntl(rd, F_GETFL), O_NONBLOCK));
        }
    }
    ~pipe_pair() {
        if (rd >= 0) {
            ::close(rd);
        }
        if (wr >= 0) {
            ::close(wr);
        }
    }
    pipe_pair(const pipe_pair &) = delete;
    pipe_pair &operator=(const pipe_pair &) = delete;
};

// Writes every byte or reports failure: a short write continues, EINTR is retried, and any other
// error or zero progress returns false so the calling check fails instead of passing on a partial
// fixture.
bool write_all(int fd, const std::vector<std::byte> &bytes) {
    std::size_t done = 0;
    while (done < bytes.size()) {
        const ssize_t n = ::write(fd, bytes.data() + done, bytes.size() - done);
        if (n < 0 && errno == EINTR) {
            continue;
        }
        if (n <= 0) {
            return false;
        }
        done += static_cast<std::size_t>(n);
    }
    return true;
}

} // namespace

GLINTFX_TEST(open_flags_are_the_fcntl_header_values) {
    const int expected = O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOCTTY;
    GLINTFX_CHECK(glintfx::evdev_open_flags() == expected);
}

GLINTFX_TEST(opened_descriptor_is_non_blocking_and_close_on_exec) {
    // /proc/self/status: a readable, non-device file whose path does not depend on the cwd.
    const auto opened = glintfx::open_evdev_device("/proc/self/status");
    GLINTFX_CHECK(opened.has_value());
    const int fd = opened.value().get();
    GLINTFX_CHECK(has_bit(::fcntl(fd, F_GETFL), O_NONBLOCK));
    GLINTFX_CHECK(has_bit(::fcntl(fd, F_GETFD), FD_CLOEXEC));
}

GLINTFX_TEST(missing_path_is_not_found_and_empty_path_is_invalid) {
    const std::string missing = std::string(__FILE__) + ".no-such-device";
    const auto gone = glintfx::open_evdev_device(missing.c_str());
    GLINTFX_CHECK(gone.has_error());
    GLINTFX_CHECK(gone.err().code() == glintfx::gltfx_err_code::not_found);
    const auto empty = glintfx::open_evdev_device("");
    GLINTFX_CHECK(empty.has_error());
    GLINTFX_CHECK(empty.err().code() == glintfx::gltfx_err_code::invalid_argument);
}

GLINTFX_TEST(errno_is_classified_into_the_named_cases) {
    GLINTFX_CHECK(glintfx::evdev_classify_errno(ENODEV) == glintfx::evdev_io_error::no_device);
    GLINTFX_CHECK(glintfx::evdev_classify_errno(EINTR) == glintfx::evdev_io_error::interrupted);
    GLINTFX_CHECK(glintfx::evdev_classify_errno(EAGAIN) == glintfx::evdev_io_error::would_block);
    GLINTFX_CHECK(glintfx::evdev_classify_errno(EIO) == glintfx::evdev_io_error::other);
}

GLINTFX_TEST(pipe_split_record_decodes_once_through_the_real_read) {
    const pipe_pair p;
    GLINTFX_CHECK(p.rd >= 0);
    glintfx::evdev_stream_reader reader;
    glintfx::evdev_record_accumulator acc;
    glintfx::evdev_device_port port;
    port.read_keys = [](glintfx::evdev_key_bits &) { return glintfx::gltfx_rslt<void>::ok(); };
    port.read_abs = [](std::uint16_t) {
        return glintfx::gltfx_rslt<glintfx::evdev_abs_info>::ok(glintfx::evdev_abs_info{});
    };
    int delivered = 0;
    const glintfx::evdev_sink sink{&delivered, [](void *ctx, const glintfx::evdev_event &) {
                                       ++*static_cast<int *>(ctx);
                                       return glintfx::gltfx_rslt<void>::ok();
                                   }};

    // 34 bytes: one whole record and the first 10 bytes of the next.
    const std::vector<std::byte> first = record(1, 30, 1);
    const std::vector<std::byte> second = record(1, 30, 0);
    std::vector<std::byte> stream = first;
    stream.insert(stream.end(), second.begin(), second.begin() + 10);
    GLINTFX_CHECK(write_all(p.wr, stream));
    const auto r1 = glintfx::evdev_pump(glintfx::make_evdev_reader(p.rd), acc,
                                        glintfx::evdev_feed{reader, port, sink});
    GLINTFX_CHECK(r1.has_value());
    GLINTFX_CHECK(r1.value() == glintfx::evdev_pump_status::drained);
    GLINTFX_CHECK(delivered == 1);
    GLINTFX_CHECK(acc.pending() == 10);

    const std::vector<std::byte> tail(second.begin() + 10, second.end());
    GLINTFX_CHECK(write_all(p.wr, tail));
    const auto r2 = glintfx::evdev_pump(glintfx::make_evdev_reader(p.rd), acc,
                                        glintfx::evdev_feed{reader, port, sink});
    GLINTFX_CHECK(r2.has_value());
    GLINTFX_CHECK(delivered == 2);
    GLINTFX_CHECK(acc.pending() == 0);
}

GLINTFX_TEST(closing_the_writer_is_a_removed_device_not_a_failure) {
    pipe_pair p;
    GLINTFX_CHECK(p.rd >= 0);
    ::close(p.wr);
    p.wr = -1;
    glintfx::evdev_stream_reader reader;
    glintfx::evdev_record_accumulator acc;
    glintfx::evdev_device_port port;
    port.read_keys = [](glintfx::evdev_key_bits &) { return glintfx::gltfx_rslt<void>::ok(); };
    port.read_abs = [](std::uint16_t) {
        return glintfx::gltfx_rslt<glintfx::evdev_abs_info>::ok(glintfx::evdev_abs_info{});
    };
    const glintfx::evdev_sink sink{nullptr, [](void *, const glintfx::evdev_event &) {
                                       return glintfx::gltfx_rslt<void>::ok();
                                   }};
    const auto r = glintfx::evdev_pump(glintfx::make_evdev_reader(p.rd), acc,
                                       glintfx::evdev_feed{reader, port, sink});
    GLINTFX_CHECK(r.has_value());
    GLINTFX_CHECK(r.value() == glintfx::evdev_pump_status::device_removed);
}

GLINTFX_TEST(reset_closes_the_descriptor_exactly_once) {
    pipe_pair p;
    GLINTFX_CHECK(p.rd >= 0);
    const int fd = p.rd;
    {
        glintfx::evdev_fd owned(fd);
        GLINTFX_CHECK(owned.valid());
        owned.reset();
        GLINTFX_CHECK(!owned.valid());
    }
    p.rd = -1; // now closed by evdev_fd; the pipe_pair must not close it again
    GLINTFX_CHECK(::fcntl(fd, F_GETFD) == -1);
    GLINTFX_CHECK(errno == EBADF);
}

GLINTFX_TEST(open_errno_for_a_vanished_device_is_not_found) {
    GLINTFX_CHECK(glintfx::evdev_open_error_code(ENOENT) == glintfx::gltfx_err_code::not_found);
    GLINTFX_CHECK(glintfx::evdev_open_error_code(ENODEV) == glintfx::gltfx_err_code::not_found);
    GLINTFX_CHECK(glintfx::evdev_open_error_code(ENXIO) == glintfx::gltfx_err_code::not_found);
    GLINTFX_CHECK(glintfx::evdev_open_error_code(EACCES) == glintfx::gltfx_err_code::io_failure);
    GLINTFX_CHECK(glintfx::evdev_open_error_code(EIO) == glintfx::gltfx_err_code::io_failure);
}
