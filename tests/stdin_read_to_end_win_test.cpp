// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/stdin_read_to_end_win_test.cpp - the Windows twin of stdin_read_to_end_test.cpp (same
// ctest name): the ReadFile source and the shared loop, on handles the test creates. No child
// process and nothing read from this process's own standard input.

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cwchar>
#include <expected>
#include <span>
#include <thread>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "platform/stdin/stdin_read_chunk_win.hpp"
#include "platform/stdin/stdin_read_to_end.hpp"

namespace {

using glintfx::platform::stdin_read_category;
using glintfx::platform::stdin_read_error;
using read_result = std::expected<std::vector<std::byte>, stdin_read_error>;

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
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

// The handle read to its end, collected: the source of this system plus the shared loop.
read_result read_handle_to_end(HANDLE handle, std::size_t chunk_bytes,
                               std::uint64_t max_bytes = 1U << 20U) {
    const auto source = glintfx::platform::open_stdin_source_win32(handle);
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

bool failed_with(const read_result &result, stdin_read_category category) {
    return !result.has_value() && result.error().category == category;
}

// Closes a handle at scope exit; release_now() closes it earlier.
class handle_owner {
  public:
    explicit handle_owner(HANDLE handle) noexcept : handle_(handle) {}
    ~handle_owner() { release_now(); }
    handle_owner(const handle_owner &) = delete;
    handle_owner &operator=(const handle_owner &) = delete;
    [[nodiscard]] HANDLE get() const noexcept { return handle_; }
    void release_now() noexcept {
        if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE) {
            static_cast<void>(CloseHandle(handle_));
        }
        handle_ = nullptr;
    }

  private:
    HANDLE handle_;
};

void write_all(HANDLE handle, std::span<const std::byte> data) {
    std::size_t done = 0;
    while (done < data.size()) {
        DWORD put = 0;
        if (WriteFile(handle, data.data() + done, static_cast<DWORD>(data.size() - done), &put,
                      nullptr) == 0) {
            return;
        }
        done += put;
    }
}

// Reads a pipe that a thread fills with `input` and then closes. With `empty_write_first` the
// thread first waits for the reader to block and writes zero bytes.
read_result read_through_pipe(std::span<const std::byte> input, std::size_t chunk_bytes,
                              std::uint64_t max_bytes = 1U << 20U, bool empty_write_first = false) {
    HANDLE read_raw = nullptr;
    HANDLE write_raw = nullptr;
    if (CreatePipe(&read_raw, &write_raw, nullptr, 0) == 0) {
        return std::unexpected(stdin_read_error{stdin_read_category::io_failure, 0});
    }
    handle_owner read_end(read_raw);
    std::jthread writer([write_raw, input, empty_write_first] {
        const handle_owner write_end(write_raw);
        if (empty_write_first) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            DWORD put = 0;
            static_cast<void>(WriteFile(write_end.get(), "", 0, &put, nullptr));
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        write_all(write_end.get(), input);
    });
    auto result = read_handle_to_end(read_end.get(), chunk_bytes, max_bytes);
    // Close the reader BEFORE joining, so a writer blocked on a full pipe ends.
    read_end.release_now();
    writer.join();
    return result;
}

std::vector<std::byte> patterned_input(std::size_t size) {
    std::vector<std::byte> bytes(size);
    for (std::size_t i = 0; i < size; ++i) {
        bytes[i] = static_cast<std::byte>((i * 31U + 7U) & 0xFFU);
    }
    return bytes;
}

constexpr std::size_t k_chunk = std::size_t{1} << 16U;

} // namespace

GLINTFX_TEST(pipe_returns_sensitive_bytes_exactly) {
    const std::vector<std::byte> input = {std::byte{0x00}, std::byte{0x0A}, std::byte{0x0D},
                                          std::byte{0x0A}, std::byte{0x1A}, std::byte{0xFF}};
    const auto result = read_through_pipe(input, k_chunk);
    GLINTFX_CHECK(result.has_value() && *result == input);
}

GLINTFX_TEST(writer_that_closes_without_writing_is_success_with_zero_bytes) {
    const auto result = read_through_pipe({}, k_chunk);
    GLINTFX_CHECK(result.has_value() && result->empty());
}

// On a Windows pipe a write of zero bytes completes the pending read with zero bytes and success.
// That is not the end of input.
GLINTFX_TEST(zero_byte_write_does_not_end_the_input) {
    const std::vector<std::byte> input = patterned_input(100);
    const auto result = read_through_pipe(input, k_chunk, 1U << 20U, true);
    GLINTFX_CHECK(result.has_value() && *result == input);
}

GLINTFX_TEST(input_above_one_chunk_is_joined_in_order) {
    const std::vector<std::byte> input = patterned_input(200000);
    const auto result = read_through_pipe(input, k_chunk);
    GLINTFX_CHECK(result.has_value() && *result == input);
}

GLINTFX_TEST(input_exactly_at_the_ceiling_passes) {
    const std::vector<std::byte> input = patterned_input(1000);
    const auto result = read_through_pipe(input, 7, 1000);
    GLINTFX_CHECK(result.has_value() && *result == input);
}

GLINTFX_TEST(input_one_byte_over_the_ceiling_is_refused_with_no_bytes) {
    const auto result = read_through_pipe(patterned_input(1001), 7, 1000);
    GLINTFX_CHECK(failed_with(result, stdin_read_category::over_ceiling));
}

// The case of `< file`: a disk handle gives the file's exact bytes and ends at its end.
GLINTFX_TEST(redirected_file_yields_its_exact_bytes) {
    wchar_t folder[MAX_PATH + 1] = {};
    wchar_t path[MAX_PATH + 1] = {};
    GLINTFX_CHECK(GetTempPathW(MAX_PATH, folder) != 0);
    GLINTFX_CHECK(GetTempFileNameW(folder, L"gfx", 0, path) != 0);
    const handle_owner file(
        CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                    FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr));
    GLINTFX_CHECK(file.get() != INVALID_HANDLE_VALUE);
    const std::vector<std::byte> expected = patterned_input(4096 * 3 + 17);
    write_all(file.get(), expected);
    GLINTFX_CHECK(SetFilePointer(file.get(), 0, nullptr, FILE_BEGIN) == 0);
    const auto result = read_handle_to_end(file.get(), 4096);
    GLINTFX_CHECK(result.has_value() && *result == expected);
}

GLINTFX_TEST(nul_device_reads_empty) {
    const handle_owner nul(
        CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr));
    GLINTFX_CHECK(nul.get() != INVALID_HANDLE_VALUE);
    const auto result = read_handle_to_end(nul.get(), k_chunk);
    GLINTFX_CHECK(result.has_value() && result->empty());
}

// A console is refused before any read. AllocConsole gives one to a runner that has none, and
// does nothing but fail when there is one already.
GLINTFX_TEST(console_input_is_refused_without_reading) {
    static_cast<void>(AllocConsole());
    const handle_owner console(CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ,
                                           nullptr, OPEN_EXISTING, 0, nullptr));
    GLINTFX_CHECK(console.get() != INVALID_HANDLE_VALUE);
    const auto result = read_handle_to_end(console.get(), k_chunk);
    GLINTFX_CHECK(failed_with(result, stdin_read_category::terminal));
}

GLINTFX_TEST(null_and_invalid_handles_fail_as_io_failure) {
    const auto none = read_handle_to_end(nullptr, k_chunk);
    GLINTFX_CHECK(failed_with(none, stdin_read_category::io_failure));
    const auto invalid = read_handle_to_end(INVALID_HANDLE_VALUE, k_chunk);
    GLINTFX_CHECK(failed_with(invalid, stdin_read_category::io_failure));
    GLINTFX_CHECK(!invalid.has_value() &&
                  invalid.error().os_code == static_cast<int>(ERROR_INVALID_HANDLE));
}

// The write end of a pipe cannot be read: the failure carries the system code, no bytes.
GLINTFX_TEST(unreadable_handle_reports_its_system_code) {
    HANDLE read_raw = nullptr;
    HANDLE write_raw = nullptr;
    GLINTFX_CHECK(CreatePipe(&read_raw, &write_raw, nullptr, 0) != 0);
    const handle_owner read_end(read_raw);
    const handle_owner write_end(write_raw);
    const auto result = read_handle_to_end(write_end.get(), k_chunk);
    GLINTFX_CHECK(failed_with(result, stdin_read_category::io_failure));
    GLINTFX_CHECK(!result.has_value() && result.error().os_code != 0);
}

// A chunk size of zero cannot make progress: it is refused, never looped on.
GLINTFX_TEST(zero_chunk_size_is_refused_without_reading) {
    const auto result = read_through_pipe(patterned_input(10), 0);
    GLINTFX_CHECK(failed_with(result, stdin_read_category::invalid_argument));
}

// A chunk size beyond what the allocator accepts is an error value, never an exception.
GLINTFX_TEST(impossible_chunk_size_reports_enomem_without_throwing) {
    const auto result = read_through_pipe(patterned_input(10), SIZE_MAX);
    GLINTFX_CHECK(failed_with(result, stdin_read_category::out_of_memory));
}

// A piece the sink cannot keep is an error value, out_of_memory, on a real read.
GLINTFX_TEST(refused_append_reports_out_of_memory) {
    HANDLE read_raw = nullptr;
    HANDLE write_raw = nullptr;
    GLINTFX_CHECK(CreatePipe(&read_raw, &write_raw, nullptr, 0) != 0);
    const handle_owner read_end(read_raw);
    handle_owner write_end(write_raw);
    write_all(write_end.get(), patterned_input(10));
    write_end.release_now();
    const auto source = glintfx::platform::open_stdin_source_win32(read_end.get());
    GLINTFX_CHECK(source.has_value());
    const auto status =
        glintfx::platform::read_to_end(*source, {&refuse_to_append, nullptr}, k_chunk, 100);
    GLINTFX_CHECK(!status.has_value() &&
                  status.error().category == stdin_read_category::out_of_memory);
}

// A standard input in non-blocking mode (the parent process left the pipe in PIPE_NOWAIT) is still
// read to its end: "no data yet" is not a failure. The writer waits before its first byte and
// between pieces, so the reader meets an empty pipe.
GLINTFX_TEST(nonblocking_pipe_with_a_slow_writer_is_read_to_the_end) {
    HANDLE read_raw = nullptr;
    HANDLE write_raw = nullptr;
    GLINTFX_CHECK(CreatePipe(&read_raw, &write_raw, nullptr, 0) != 0);
    handle_owner read_end(read_raw);
    DWORD mode = PIPE_READMODE_BYTE | PIPE_NOWAIT;
    GLINTFX_CHECK(SetNamedPipeHandleState(read_end.get(), &mode, nullptr, nullptr) != 0);
    const std::vector<std::byte> input = patterned_input(3000);
    std::jthread writer([write_raw, &input] {
        const handle_owner write_end(write_raw);
        for (std::size_t done = 0; done < input.size(); done += 1000) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            write_all(write_end.get(), std::span(input).subspan(done, 1000));
        }
    });
    const auto result = read_handle_to_end(read_end.get(), k_chunk);
    read_end.release_now();
    writer.join();
    GLINTFX_CHECK(result.has_value() && *result == input);
}

// A message-mode pipe answers a message longer than the buffer with ERROR_MORE_DATA and the first
// part of it. That is not a failure: the whole message is read, and then the end of input.
GLINTFX_TEST(message_longer_than_one_chunk_on_a_message_pipe_is_read_whole) {
    wchar_t name[64] = {};
    static_cast<void>(
        swprintf_s(name, L"\\\\.\\pipe\\glintfx_stdin_message_%lu", GetCurrentProcessId()));
    handle_owner read_end(CreateNamedPipeW(name, PIPE_ACCESS_INBOUND,
                                           PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT, 1,
                                           0, 0, 0, nullptr));
    GLINTFX_CHECK(read_end.get() != INVALID_HANDLE_VALUE);
    const HANDLE write_raw =
        CreateFileW(name, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    GLINTFX_CHECK(write_raw != INVALID_HANDLE_VALUE);
    const std::vector<std::byte> input = patterned_input(k_chunk + 1);
    std::jthread writer([write_raw, &input] {
        const handle_owner write_end(write_raw);
        write_all(write_end.get(), input);
    });
    const auto result = read_handle_to_end(read_end.get(), k_chunk);
    read_end.release_now();
    writer.join();
    GLINTFX_CHECK(result.has_value() && *result == input);
}
