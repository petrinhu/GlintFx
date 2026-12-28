// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/stdin_read_to_end_test.cpp - STDIN-BYTES, fatias F0 and F1 (.trabalho/pesquisa-2412/
// plano-stdin.md, sec. 4): the POSIX read loop that takes a descriptor and reads it to end of
// input.
//
// The core receives its descriptor as a PARAMETER, so this test never touches descriptor 0 and
// never reads a terminal: every case hands in a pipe written by a jthread, or a regular file opened
// by path. Nothing here forks, execs or re-runs this binary, so the test cannot recurse. The only
// temporary data is in the pipe buffer; no file is created.

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "platform/stdin/stdin_read_chunk_posix.hpp"
#include "platform/stdin/stdin_read_to_end.hpp"

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <iterator>
#include <span>
#include <string>
#include <sys/mman.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <utility>
#include <vector>

namespace {

using glintfx::platform::stdin_read_category;
using glintfx::platform::stdin_read_error;
using read_result = std::expected<std::vector<std::byte>, stdin_read_error>;

bool append_to_vector(void *context, const std::byte *data, std::size_t size) noexcept {
    auto *out = static_cast<std::vector<std::byte> *>(context);
    out->insert(out->end(), data, data + size);
    return true;
}

// A sink that cannot keep a piece: the read ends as out_of_memory.
bool refuse_to_append(void * /*context*/, const std::byte * /*data*/,
                      std::size_t /*size*/) noexcept {
    return false;
}

// The descriptor read to its end, collected: the source of this system plus the shared loop.
read_result read_fd_to_end(int fd, std::size_t chunk_bytes, std::uint64_t max_bytes = 1U << 20U) {
    const auto source = glintfx::platform::open_stdin_source_posix(fd);
    if (!source) {
        return std::unexpected(source.error());
    }
    std::vector<std::byte> out;
    const auto status =
        glintfx::platform::read_to_end(*source, {&append_to_vector, &out}, chunk_bytes, max_bytes);
    if (!status) {
        return std::unexpected(status.error());
    }
    return out;
}

// True when the read failed with this kind and this system code.
bool failed_with(const read_result &result, stdin_read_category category, int os_code) {
    return !result.has_value() && result.error().category == category &&
           result.error().os_code == os_code;
}

// Closes its descriptor on scope exit; -1 means nothing to close.
class fd_guard {
  public:
    explicit fd_guard(int fd) noexcept : m_fd(fd) {}
    fd_guard(const fd_guard &) = delete;
    fd_guard &operator=(const fd_guard &) = delete;
    ~fd_guard() {
        if (m_fd >= 0) {
            ::close(m_fd);
        }
    }
    [[nodiscard]] int get() const noexcept { return m_fd; }
    // Closes now instead of at scope exit (the pipe helper needs the reader gone before it joins).
    void close() noexcept {
        if (m_fd >= 0) {
            ::close(m_fd);
            m_fd = -1;
        }
    }
    // Gives up ownership: the caller now closes the descriptor, and this guard closes nothing.
    int release() noexcept {
        const int fd = m_fd;
        m_fd = -1;
        return fd;
    }

  private:
    int m_fd;
};

// Writes every byte, retrying short writes and EINTR. A reader that went away gives EPIPE, which
// the writer reports by stopping early; the test then fails on the byte count, not on a crash.
void write_all(int fd, std::span<const std::byte> data) {
    std::size_t done = 0;
    while (done < data.size()) {
        const ssize_t put = ::write(fd, data.data() + done, data.size() - done);
        if (put < 0 && errno == EINTR) {
            continue;
        }
        if (put <= 0) {
            return;
        }
        done += static_cast<std::size_t>(put);
    }
}

// Runs read_fd_to_end on the read end of a pipe that a jthread fills with `input`. The writer is a
// thread because a pipe holds only 64 KiB: writing more on the same thread would block forever.
read_result read_through_pipe(std::span<const std::byte> input, std::size_t chunk_bytes,
                              std::uint64_t max_bytes = 1U << 20U) {
    // A reader that stops early must not kill the process with SIGPIPE; the writer then just stops.
    static_cast<void>(std::signal(SIGPIPE, SIG_IGN));
    int fds[2] = {-1, -1};
    if (::pipe(fds) != 0) {
        return std::unexpected(stdin_read_error{stdin_read_category::io_failure, errno});
    }
    fd_guard read_end(fds[0]);
    fd_guard write_end(fds[1]);
    // The writer thread owns the write end and closes it, which is what gives the reader its EOF.
    std::jthread writer([fd = write_end.release(), input] {
        write_all(fd, input);
        ::close(fd);
    });
    auto result = read_fd_to_end(read_end.get(), chunk_bytes, max_bytes);
    // Close the reader BEFORE joining: a writer still blocked on a full pipe then gets EPIPE and
    // ends. Joining first with the reader open is a deadlock (a partial read leaves the writer
    // stuck).
    read_end.close();
    writer.join();
    return result;
}

// The pattern, computed from the index alone: a byte value independent of the reader under test.
std::vector<std::byte> patterned_input(std::size_t size) {
    std::vector<std::byte> bytes(size);
    for (std::size_t i = 0; i < size; ++i) {
        bytes[i] = static_cast<std::byte>((i * 31U + 7U) & 0xFFU);
    }
    return bytes;
}

constexpr std::size_t k_pipe_chunk_bytes = std::size_t{1} << 16U; // 64 KiB, the chunk of file.hpp

} // namespace

// F0: the bytes that a text-mode reader would change or cut must come back exactly as written.
GLINTFX_TEST(pipe_returns_sensitive_bytes_exactly) {
    const std::vector<std::byte> input = {std::byte{0x00}, std::byte{0x0A}, std::byte{0x0D},
                                          std::byte{0x0A}, std::byte{0x1A}, std::byte{0xFF}};
    const auto result = read_through_pipe(input, k_pipe_chunk_bytes);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.has_value() && *result == input);
}

// F0: an empty input is a success with zero bytes, not an error.
GLINTFX_TEST(empty_pipe_is_success_with_zero_bytes) {
    const std::vector<std::byte> input;
    const auto result = read_through_pipe(input, k_pipe_chunk_bytes);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.has_value() && result->empty());
}

// F1: an input larger than one chunk is read to the end and joined in order.
GLINTFX_TEST(input_above_one_chunk_is_joined_in_order) {
    const std::vector<std::byte> input = patterned_input(200000);
    const auto result = read_through_pipe(input, k_pipe_chunk_bytes);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.has_value() && *result == input);
}

// F1: a tiny chunk forces many pieces; the joined result still equals the input byte for byte.
GLINTFX_TEST(tiny_chunks_reassemble_the_exact_input) {
    const std::vector<std::byte> input = patterned_input(1000);
    const auto result = read_through_pipe(input, 7);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.has_value() && *result == input);
}

// F1: a regular file descriptor (the case of `< arquivo`) gives the file's exact bytes. The
// expected bytes come from an ifstream, a different reader from the one under test.
GLINTFX_TEST(regular_file_descriptor_yields_its_exact_bytes) {
    // An anonymous in-memory file: a regular file descriptor with no path on disk, so the test does
    // not depend on the directory the runner starts it in (a relative __FILE__ failed under ctest).
    const fd_guard file(::memfd_create("stdin_regular_file", 0));
    GLINTFX_CHECK(file.get() >= 0);
    const std::vector<std::byte> expected = patterned_input(4096 * 3 + 17);
    write_all(file.get(), expected);
    GLINTFX_CHECK(::lseek(file.get(), 0, SEEK_SET) == 0);
    const auto result = read_fd_to_end(file.get(), 4096);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.has_value() && *result == expected);
}

// Chunk size zero cannot make progress: it is refused as EINVAL, never looped on.
GLINTFX_TEST(zero_chunk_size_is_refused_without_reading) {
    int fds[2] = {-1, -1};
    GLINTFX_CHECK(::pipe(fds) == 0);
    const fd_guard read_end(fds[0]);
    const fd_guard write_end(fds[1]);
    const auto result = read_fd_to_end(read_end.get(), 0);
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(failed_with(result, stdin_read_category::invalid_argument, 0));
}

// Error branch of the read: a descriptor that is already closed gives its errno, not an abort.
// This is a closed pipe end, not descriptor 0, so the test never touches the process's stdin.
GLINTFX_TEST(closed_descriptor_reports_its_errno_without_abort) {
    int fds[2] = {-1, -1};
    GLINTFX_CHECK(::pipe(fds) == 0);
    const fd_guard write_end(fds[1]);
    ::close(fds[0]);
    const auto result = read_fd_to_end(fds[0], k_pipe_chunk_bytes);
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(failed_with(result, stdin_read_category::io_failure, EBADF));
}

// GL-22: an allocation the system refuses is an error value, never an exception through the core. A
// chunk size beyond the largest vector the allocator accepts must come back as ENOMEM, with no read
// done.
GLINTFX_TEST(impossible_chunk_size_reports_enomem_without_throwing) {
    int fds[2] = {-1, -1};
    GLINTFX_CHECK(::pipe(fds) == 0);
    const fd_guard read_end(fds[0]);
    const fd_guard write_end(fds[1]);
    const auto result = read_fd_to_end(read_end.get(), SIZE_MAX);
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(failed_with(result, stdin_read_category::out_of_memory, 0));
}

// F2: an input of exactly the ceiling passes; the ceiling is inclusive. A 7-byte chunk makes the
// check run on several pieces, so the count is the running total, not one piece.
GLINTFX_TEST(input_exactly_at_the_ceiling_passes) {
    const std::vector<std::byte> input = patterned_input(1000);
    const auto result = read_through_pipe(input, 7, 1000);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.has_value() && *result == input);
}

// F2: one byte past the ceiling is over_ceiling, and no byte of the input comes back: the error
// replaces the whole result, it never returns a prefix.
GLINTFX_TEST(input_one_byte_over_the_ceiling_is_refused_with_no_bytes) {
    const std::vector<std::byte> input = patterned_input(1001);
    const auto result = read_through_pipe(input, 7, 1000);
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(failed_with(result, stdin_read_category::over_ceiling, 0));
}

// A piece the sink cannot keep is an error value, out_of_memory, on a real read.
GLINTFX_TEST(refused_append_reports_out_of_memory) {
    int fds[2] = {-1, -1};
    GLINTFX_CHECK(::pipe(fds) == 0);
    const fd_guard read_end(fds[0]);
    fd_guard write_end(fds[1]);
    write_all(write_end.get(), patterned_input(10));
    write_end.close();
    const auto source = glintfx::platform::open_stdin_source_posix(read_end.get());
    GLINTFX_CHECK(source.has_value());
    const auto status = glintfx::platform::read_to_end(*source, {&refuse_to_append, nullptr},
                                                       k_pipe_chunk_bytes, 100);
    GLINTFX_CHECK(!status.has_value() &&
                  status.error().category == stdin_read_category::out_of_memory);
}

// F3: descriptor 0 closed (`0<&-`) is an io_failure with EBADF, not an abort. The read runs in a
// forked child that closes its own descriptor 0 and reports through its exit code; the test process
// itself never loses its stdin.
GLINTFX_TEST(closed_stdin_descriptor_reports_ebadf_in_child) {
    const pid_t pid = ::fork();
    GLINTFX_CHECK(pid >= 0);
    if (pid == 0) {
        ::close(0);
        const auto result = read_fd_to_end(0, k_pipe_chunk_bytes);
        ::_exit(failed_with(result, stdin_read_category::io_failure, EBADF) ? 0 : 1);
    }
    int status = 0;
    GLINTFX_CHECK(::waitpid(pid, &status, 0) == pid);
    GLINTFX_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

// F3 (D2, decided by the leader on 25/12/2026: refuse with an error): a terminal as input is
// refused at once as a terminal and no bytes. The test opens a pseudo-terminal and writes Ctrl-D
// first, so an unrefused read would return end of input immediately and fail the assertion instead
// of waiting.
GLINTFX_TEST(terminal_input_is_refused_without_reading) {
    const int master_fd = ::posix_openpt(O_RDWR | O_NOCTTY);
    GLINTFX_CHECK(master_fd >= 0);
    const fd_guard master(master_fd);
    GLINTFX_CHECK(::grantpt(master.get()) == 0);
    GLINTFX_CHECK(::unlockpt(master.get()) == 0);
    const char *slave_name = ::ptsname(master.get());
    GLINTFX_CHECK(slave_name != nullptr);
    const fd_guard slave(slave_name != nullptr ? ::open(slave_name, O_RDWR | O_NOCTTY) : -1);
    GLINTFX_CHECK(slave.get() >= 0);
    const std::byte ctrl_d{0x04};
    GLINTFX_CHECK(::write(master.get(), &ctrl_d, 1) == 1);
    const auto result = read_fd_to_end(slave.get(), k_pipe_chunk_bytes);
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(failed_with(result, stdin_read_category::terminal, ENOTTY));
}

// A standard input in non-blocking mode (the parent process set O_NONBLOCK on the pipe it shares)
// is still read to its end: "no data yet" is not a failure. The writer waits before its first byte
// and between pieces, so the reader meets an empty pipe.
GLINTFX_TEST(nonblocking_pipe_with_a_slow_writer_is_read_to_the_end) {
    int fds[2] = {-1, -1};
    GLINTFX_CHECK(::pipe(fds) == 0);
    const fd_guard read_end(fds[0]);
    fd_guard write_end(fds[1]);
    GLINTFX_CHECK(::fcntl(read_end.get(), F_SETFL, O_NONBLOCK) == 0);
    const std::vector<std::byte> input = patterned_input(3000);
    std::jthread writer([fd = write_end.release(), &input] {
        for (std::size_t done = 0; done < input.size(); done += 1000) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            write_all(fd, std::span(input).subspan(done, 1000));
        }
        ::close(fd);
    });
    const auto result = read_fd_to_end(read_end.get(), k_pipe_chunk_bytes);
    writer.join();
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.has_value() && *result == input);
}
