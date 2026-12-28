// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include <array>
#include <atomic>
#include <cerrno>
#include <cstddef>
#include <fcntl.h>
#include <signal.h>
#include <span>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/standard_stream.hpp"
#include "platform/wayland/standard_stream.hpp"

// standard_stream_posix_test.cpp - TEXTO-SAIDA-AVISA-FALHA F1 (Linux only). Real pipes and the real
// signal machinery, no window and no container (GL-09 amended 26/11/2026: nothing here opens a
// window). Every case first checks its own precondition (SIGPIPE at SIG_DFL), so a parent that
// left SIGPIPE ignored cannot make a red case look green. The raw write used as control runs with
// SIGPIPE ignored only inside the test, and its EPIPE is checked before the case means anything.

namespace {

using glintfx::platform::standard_stream_error;
using glintfx::platform::write_standard_fd;

// Owns a file descriptor and closes it at scope exit.
class fd_owner {
  public:
    explicit fd_owner(int fd) noexcept : fd_(fd) {}
    ~fd_owner() { close_now(); }
    fd_owner(const fd_owner &) = delete;
    fd_owner &operator=(const fd_owner &) = delete;
    [[nodiscard]] int get() const noexcept { return fd_; }
    void close_now() noexcept {
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
    }

  private:
    int fd_;
};

// A pipe whose read end is already closed: the write end now means EPIPE.
struct closed_pipe {
    closed_pipe() {
        int fds[2] = {-1, -1};
        GLINTFX_CHECK(::pipe(fds) == 0);
        ::close(fds[0]);
        write_end = fds[1];
    }
    ~closed_pipe() { ::close(write_end); }
    int write_end = -1;
};

// Restores the process disposition of SIGPIPE when the case ends, whatever happens inside it.
class sigpipe_disposition_restore {
  public:
    sigpipe_disposition_restore() noexcept {
        static_cast<void>(::sigaction(SIGPIPE, nullptr, &saved_));
    }
    ~sigpipe_disposition_restore() { static_cast<void>(::sigaction(SIGPIPE, &saved_, nullptr)); }
    sigpipe_disposition_restore(const sigpipe_disposition_restore &) = delete;
    sigpipe_disposition_restore &operator=(const sigpipe_disposition_restore &) = delete;

  private:
    struct sigaction saved_{};
};

// Restores the thread signal mask when the case ends, whatever happens inside it.
class thread_mask_restore {
  public:
    thread_mask_restore() noexcept {
        static_cast<void>(::pthread_sigmask(SIG_SETMASK, nullptr, &saved_));
    }
    ~thread_mask_restore() { static_cast<void>(::pthread_sigmask(SIG_SETMASK, &saved_, nullptr)); }
    thread_mask_restore(const thread_mask_restore &) = delete;
    thread_mask_restore &operator=(const thread_mask_restore &) = delete;

  private:
    sigset_t saved_{};
};

[[nodiscard]] bool sigpipe_is_default() noexcept {
    struct sigaction current{};
    if (::sigaction(SIGPIPE, nullptr, &current) != 0) {
        return false;
    }
    return current.sa_handler == SIG_DFL;
}

[[nodiscard]] bool sigpipe_is_pending() noexcept {
    sigset_t pending{};
    if (::sigpending(&pending) != 0) {
        return false;
    }
    return ::sigismember(&pending, SIGPIPE) == 1;
}

// Control: a raw write with SIGPIPE ignored must fail with EPIPE, or the case proves nothing.
[[nodiscard]] int raw_write_errno_on_closed_pipe(int fd) noexcept {
    struct sigaction ignore{};
    ignore.sa_handler = SIG_IGN;
    struct sigaction previous{};
    static_cast<void>(::sigaction(SIGPIPE, &ignore, &previous));
    const std::array<std::byte, 1> one{std::byte{'x'}};
    const ssize_t taken = ::write(fd, one.data(), one.size());
    const int os_error = taken < 0 ? errno : 0;
    static_cast<void>(::sigaction(SIGPIPE, &previous, nullptr));
    return os_error;
}

[[nodiscard]] std::array<bool, 65> mask_bits() noexcept {
    sigset_t current{};
    static_cast<void>(::pthread_sigmask(SIG_BLOCK, nullptr, &current));
    std::array<bool, 65> bits{};
    for (int sig = 1; sig < 65; ++sig) {
        bits[static_cast<std::size_t>(sig)] = ::sigismember(&current, sig) == 1;
    }
    return bits;
}

[[nodiscard]] std::span<const std::byte> one_byte_payload() noexcept {
    static constexpr std::array<std::byte, 3> bytes{std::byte{'a'}, std::byte{'b'}, std::byte{'c'}};
    return bytes;
}

std::atomic<int> g_sigpipe_handler_calls{0};

void count_sigpipe(int) noexcept { g_sigpipe_handler_calls.fetch_add(1); }

} // namespace

GLINTFX_TEST(closed_pipe_returns_broken_pipe_and_the_process_survives) {
    GLINTFX_CHECK(sigpipe_is_default());
    const sigpipe_disposition_restore restore_disposition;
    const closed_pipe pipe;
    GLINTFX_CHECK(raw_write_errno_on_closed_pipe(pipe.write_end) == EPIPE);

    const auto result = write_standard_fd(pipe.write_end, one_byte_payload());
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().kind == standard_stream_error::broken_pipe);
}

GLINTFX_TEST(closed_pipe_never_runs_a_consumer_sigpipe_handler) {
    GLINTFX_CHECK(sigpipe_is_default());
    const sigpipe_disposition_restore restore_disposition;
    const closed_pipe pipe;
    struct sigaction handler{};
    handler.sa_handler = count_sigpipe;
    GLINTFX_CHECK(::sigaction(SIGPIPE, &handler, nullptr) == 0);
    g_sigpipe_handler_calls.store(0);

    [[maybe_unused]] const auto unused_attempt =
        write_standard_fd(pipe.write_end, one_byte_payload());
    GLINTFX_CHECK(g_sigpipe_handler_calls.load() == 0);
}

GLINTFX_TEST(closed_pipe_leaves_no_sigpipe_pending_when_the_mask_was_open) {
    GLINTFX_CHECK(sigpipe_is_default());
    const thread_mask_restore restore_mask;
    const closed_pipe pipe;
    [[maybe_unused]] const auto unused_attempt =
        write_standard_fd(pipe.write_end, one_byte_payload());
    GLINTFX_CHECK(!sigpipe_is_pending());
}

GLINTFX_TEST(closed_pipe_leaves_no_sigpipe_pending_when_the_mask_blocked_it) {
    GLINTFX_CHECK(sigpipe_is_default());
    const thread_mask_restore restore_mask;
    sigset_t block{};
    ::sigemptyset(&block);
    ::sigaddset(&block, SIGPIPE);
    GLINTFX_CHECK(::pthread_sigmask(SIG_BLOCK, &block, nullptr) == 0);
    const closed_pipe pipe;

    [[maybe_unused]] const auto unused_attempt =
        write_standard_fd(pipe.write_end, one_byte_payload());
    GLINTFX_CHECK(!sigpipe_is_pending());
}

GLINTFX_TEST(dev_full_returns_no_space_with_enospc) {
    GLINTFX_CHECK(sigpipe_is_default());
    const int raw = ::open("/dev/full", O_WRONLY);
    GLINTFX_CHECK(raw >= 0);
    const fd_owner full(raw);

    const auto result = write_standard_fd(full.get(), one_byte_payload());
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().kind == standard_stream_error::no_space);
    GLINTFX_CHECK(result.error().os_code == ENOSPC);
}

GLINTFX_TEST(open_pipe_delivers_every_byte_in_order_across_partial_writes) {
    GLINTFX_CHECK(sigpipe_is_default());
    int fds[2] = {-1, -1};
    GLINTFX_CHECK(::pipe(fds) == 0);
    const fd_owner read_end(fds[0]);

    // Larger than the default pipe buffer, so the kernel takes it in several writes.
    std::vector<std::byte> payload(200UZ * 1024UZ);
    for (std::size_t i = 0; i < payload.size(); ++i) {
        payload[i] = static_cast<std::byte>(i % 251U);
    }
    std::vector<std::byte> received;
    received.reserve(payload.size());
    std::jthread reader([&received, fd = read_end.get()] {
        std::array<std::byte, 4096> chunk{};
        for (;;) {
            const ssize_t got = ::read(fd, chunk.data(), chunk.size());
            if (got <= 0) {
                return;
            }
            received.insert(received.end(), chunk.begin(), chunk.begin() + got);
        }
    });

    // Declared after the reader on purpose: if a check throws, this descriptor closes first, the
    // reader sees end of file, and the jthread destructor's join cannot block forever.
    fd_owner write_end(fds[1]);
    const auto result = write_standard_fd(write_end.get(), payload);
    GLINTFX_CHECK(result.has_value());
    write_end.close_now();
    reader.join();
    GLINTFX_CHECK(received == payload);
}

GLINTFX_TEST(signal_disposition_is_identical_before_and_after_the_call) {
    GLINTFX_CHECK(sigpipe_is_default());
    const sigpipe_disposition_restore restore_disposition;
    const closed_pipe pipe;
    struct sigaction before{};
    struct sigaction after{};
    GLINTFX_CHECK(::sigaction(SIGPIPE, nullptr, &before) == 0);
    [[maybe_unused]] const auto unused_attempt =
        write_standard_fd(pipe.write_end, one_byte_payload());
    GLINTFX_CHECK(::sigaction(SIGPIPE, nullptr, &after) == 0);
    GLINTFX_CHECK(before.sa_handler == after.sa_handler);
    GLINTFX_CHECK(before.sa_flags == after.sa_flags);
}

GLINTFX_TEST(thread_signal_mask_is_identical_before_and_after_the_call) {
    GLINTFX_CHECK(sigpipe_is_default());
    const closed_pipe pipe;

    for (const bool start_blocked : {false, true}) {
        const thread_mask_restore restore_mask;
        if (start_blocked) {
            sigset_t block{};
            ::sigemptyset(&block);
            ::sigaddset(&block, SIGPIPE);
            GLINTFX_CHECK(::pthread_sigmask(SIG_BLOCK, &block, nullptr) == 0);
        }
        const auto before = mask_bits();
        [[maybe_unused]] const auto unused_attempt =
            write_standard_fd(pipe.write_end, one_byte_payload());
        const auto after = mask_bits();
        GLINTFX_CHECK(before == after);
    }
}

GLINTFX_TEST(sigpipe_already_pending_stays_pending_after_the_call) {
    GLINTFX_CHECK(sigpipe_is_default());
    const thread_mask_restore restore_mask;
    sigset_t block{};
    ::sigemptyset(&block);
    ::sigaddset(&block, SIGPIPE);
    GLINTFX_CHECK(::pthread_sigmask(SIG_BLOCK, &block, nullptr) == 0);
    const closed_pipe pipe;

    // Pend a SIGPIPE on this thread before the call, while it is blocked.
    GLINTFX_CHECK(::raise(SIGPIPE) == 0);
    GLINTFX_CHECK(sigpipe_is_pending());

    [[maybe_unused]] const auto unused_attempt =
        write_standard_fd(pipe.write_end, one_byte_payload());
    GLINTFX_CHECK(sigpipe_is_pending());

    // Clear it before the mask is restored, so it cannot reach later cases.
    const timespec no_wait{0, 0};
    static_cast<void>(::sigtimedwait(&block, nullptr, &no_wait));
}

GLINTFX_TEST(two_threads_writing_one_closed_pipe_both_get_broken_pipe_without_hanging) {
    GLINTFX_CHECK(sigpipe_is_default());
    const closed_pipe pipe;
    std::atomic<int> wrong_answers{0};

    const auto writer = [&wrong_answers, fd = pipe.write_end] {
        for (int i = 0; i < 100; ++i) {
            const auto result = write_standard_fd(fd, one_byte_payload());
            if (result.has_value() || result.error().kind != standard_stream_error::broken_pipe) {
                wrong_answers.fetch_add(1);
            }
        }
    };
    {
        const std::jthread first(writer);
        const std::jthread second(writer);
    }
    GLINTFX_CHECK(wrong_answers.load() == 0);
}

// Twin of win32_null_and_invalid_handles_fail_as_io_failure: an invalid descriptor is an
// io_failure.
GLINTFX_TEST(invalid_descriptor_returns_io_failure_with_ebadf) {
    GLINTFX_CHECK(sigpipe_is_default());
    const auto result = write_standard_fd(-1, one_byte_payload());
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().kind == standard_stream_error::io_failure);
    GLINTFX_CHECK(result.error().os_code == EBADF);
}
