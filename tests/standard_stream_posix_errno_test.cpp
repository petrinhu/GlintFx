// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <functional>
#include <span>
#include <sys/types.h>
#include <vector>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/standard_stream.hpp"

// standard_stream_posix_errno_test.cpp - TEXTO-SAIDA-AVISA-FALHA F1 (Linux only). The errno mapping
// and the single write attempt, with a fake syscall: EINTR is retried, EAGAIN and zero bytes are
// not, and a partial kernel write is assembled by the loop. The fake is the external-I/O seam.

namespace {

using glintfx::platform::failure_from_errno;
using glintfx::platform::standard_stream_error;
using glintfx::platform::write_some_fd;

// Scripted kernel: each call returns the next scripted result and sets errno when it fails.
class fake_write {
  public:
    struct step {
        ssize_t result;
        int os_error;
    };

    explicit fake_write(std::vector<step> script) : script_(std::move(script)) {}

    ssize_t operator()(int /*fd*/, const void *data, std::size_t size) noexcept {
        ++calls_;
        if (next_ >= script_.size()) {
            errno = EIO;
            return -1;
        }
        const step s = script_[next_++];
        if (s.result < 0) {
            errno = s.os_error;
            return -1;
        }
        const auto taken = std::min(static_cast<std::size_t>(s.result), size);
        const auto *bytes = static_cast<const std::byte *>(data);
        sink_.insert(sink_.end(), bytes, bytes + taken);
        return static_cast<ssize_t>(taken);
    }

    [[nodiscard]] int calls() const noexcept { return calls_; }
    [[nodiscard]] const std::vector<std::byte> &sink() const noexcept { return sink_; }

  private:
    std::vector<step> script_;
    std::size_t next_ = 0;
    int calls_ = 0;
    std::vector<std::byte> sink_;
};

const std::byte k_payload[] = {std::byte{'o'}, std::byte{'k'}, std::byte{'!'}};

} // namespace

GLINTFX_TEST(errno_mapping_separates_broken_pipe_no_space_and_the_rest) {
    GLINTFX_CHECK(failure_from_errno(EPIPE).kind == standard_stream_error::broken_pipe);
    GLINTFX_CHECK(failure_from_errno(ENOSPC).kind == standard_stream_error::no_space);
    GLINTFX_CHECK(failure_from_errno(EDQUOT).kind == standard_stream_error::no_space);
    GLINTFX_CHECK(failure_from_errno(EAGAIN).kind == standard_stream_error::io_failure);
    GLINTFX_CHECK(failure_from_errno(EBADF).kind == standard_stream_error::io_failure);
    GLINTFX_CHECK(failure_from_errno(0).kind == standard_stream_error::io_failure);
}

GLINTFX_TEST(errno_mapping_keeps_the_raw_code_for_the_log) {
    GLINTFX_CHECK(failure_from_errno(EBADF).os_code == EBADF);
    GLINTFX_CHECK(failure_from_errno(EPIPE).os_code == EPIPE);
}

GLINTFX_TEST(single_attempt_retries_eintr_and_then_succeeds) {
    fake_write kernel({{-1, EINTR}, {-1, EINTR}, {3, 0}});
    const auto attempt = write_some_fd(1, std::span<const std::byte>(k_payload), std::ref(kernel));
    GLINTFX_CHECK(attempt.has_value());
    GLINTFX_CHECK(*attempt == 3);
    GLINTFX_CHECK(kernel.calls() == 3);
}

GLINTFX_TEST(single_attempt_does_not_retry_eagain) {
    fake_write kernel({{-1, EAGAIN}, {3, 0}});
    const auto attempt = write_some_fd(1, std::span<const std::byte>(k_payload), std::ref(kernel));
    GLINTFX_CHECK(!attempt.has_value());
    GLINTFX_CHECK(attempt.error().kind == standard_stream_error::io_failure);
    GLINTFX_CHECK(kernel.calls() == 1);
}

GLINTFX_TEST(single_attempt_reports_zero_bytes_as_failure_without_retrying) {
    fake_write kernel({{0, 0}, {3, 0}});
    const auto attempt = write_some_fd(1, std::span<const std::byte>(k_payload), std::ref(kernel));
    GLINTFX_CHECK(!attempt.has_value());
    GLINTFX_CHECK(kernel.calls() == 1);
}

GLINTFX_TEST(single_attempt_reports_epipe_with_its_errno) {
    fake_write kernel({{-1, EPIPE}});
    const auto attempt = write_some_fd(1, std::span<const std::byte>(k_payload), std::ref(kernel));
    GLINTFX_CHECK(!attempt.has_value());
    GLINTFX_CHECK(attempt.error().kind == standard_stream_error::broken_pipe);
    GLINTFX_CHECK(attempt.error().os_code == EPIPE);
}
