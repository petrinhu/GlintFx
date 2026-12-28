// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include <array>
#include <cstddef>
#include <cstdio>
#include <span>
#include <thread>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/standard_stream.hpp"

// win32_standard_stream_test.cpp - TEXTO-SAIDA-AVISA-FALHA F2 (Windows only). Real anonymous pipes,
// no child process, no window: the test is incapable of recursion. The control write comes first:
// it must fail on the raw handle, or the case proves nothing. The broken-pipe case accepts either
// code Windows may return (ERROR_BROKEN_PIPE for the first write, ERROR_NO_DATA after it) and
// prints the raw code it actually saw, so the CI log shows which one ran.

namespace {

using glintfx::platform::failure_from_win32;
using glintfx::platform::standard_stream_error;
using glintfx::platform::write_standard_handle;

// Closes a handle at scope exit; a null handle is ignored.
class handle_owner {
  public:
    explicit handle_owner(HANDLE handle) noexcept : handle_(handle) {}
    ~handle_owner() {
        if (handle_ != nullptr) {
            static_cast<void>(CloseHandle(handle_));
        }
    }
    handle_owner(const handle_owner &) = delete;
    handle_owner &operator=(const handle_owner &) = delete;
    [[nodiscard]] HANDLE get() const noexcept { return handle_; }
    void release_now() noexcept {
        static_cast<void>(CloseHandle(handle_));
        handle_ = nullptr;
    }

  private:
    HANDLE handle_;
};

[[nodiscard]] std::span<const std::byte> one_byte_payload() noexcept {
    static constexpr std::array<std::byte, 3> bytes{std::byte{'w'}, std::byte{'i'}, std::byte{'n'}};
    return bytes;
}

} // namespace

GLINTFX_TEST(win32_mapping_sends_broken_pipe_codes_to_broken_pipe) {
    GLINTFX_CHECK(failure_from_win32(109UL).kind == standard_stream_error::broken_pipe);
    GLINTFX_CHECK(failure_from_win32(232UL).kind == standard_stream_error::broken_pipe);
    GLINTFX_CHECK(failure_from_win32(109UL).os_code == 109);
}

GLINTFX_TEST(win32_mapping_sends_disk_full_codes_to_no_space) {
    GLINTFX_CHECK(failure_from_win32(112UL).kind == standard_stream_error::no_space);
    GLINTFX_CHECK(failure_from_win32(39UL).kind == standard_stream_error::no_space);
}

GLINTFX_TEST(win32_mapping_sends_other_codes_to_io_failure) {
    GLINTFX_CHECK(failure_from_win32(6UL).kind == standard_stream_error::io_failure);
}

GLINTFX_TEST(win32_null_and_invalid_handles_fail_as_io_failure) {
    const auto null_result = write_standard_handle(nullptr, one_byte_payload());
    GLINTFX_CHECK(!null_result.has_value());
    GLINTFX_CHECK(null_result.error().kind == standard_stream_error::io_failure);

    const auto invalid_result = write_standard_handle(INVALID_HANDLE_VALUE, one_byte_payload());
    GLINTFX_CHECK(!invalid_result.has_value());
    GLINTFX_CHECK(invalid_result.error().kind == standard_stream_error::io_failure);
}

GLINTFX_TEST(win32_pipe_with_reader_delivers_the_bytes) {
    HANDLE read_raw = nullptr;
    HANDLE write_raw = nullptr;
    GLINTFX_CHECK(CreatePipe(&read_raw, &write_raw, nullptr, 0) != 0);
    const handle_owner read_end(read_raw);
    const handle_owner write_end(write_raw);

    const auto result = write_standard_handle(write_end.get(), one_byte_payload());
    GLINTFX_CHECK(result.has_value());

    std::array<char, 3> got{};
    DWORD read_count = 0;
    GLINTFX_CHECK(ReadFile(read_end.get(), got.data(), 3, &read_count, nullptr) != 0);
    GLINTFX_CHECK(read_count == 3);
    GLINTFX_CHECK(got[0] == 'w' && got[1] == 'i' && got[2] == 'n');
}

GLINTFX_TEST(win32_closed_read_end_returns_broken_pipe) {
    HANDLE read_raw = nullptr;
    HANDLE write_raw = nullptr;
    GLINTFX_CHECK(CreatePipe(&read_raw, &write_raw, nullptr, 0) != 0);
    const handle_owner write_end(write_raw);
    handle_owner read_end(read_raw);
    read_end.release_now();

    // Control: the raw write must fail on this handle, and the code is printed for the CI log.
    DWORD raw_written = 0;
    const BOOL raw_ok = WriteFile(write_end.get(), "x", 1, &raw_written, nullptr);
    const DWORD raw_code = GetLastError();
    (void)std::fprintf(stderr, "win32_standard_stream_test: raw WriteFile ok=%d code=%lu\n",
                       static_cast<int>(raw_ok), static_cast<unsigned long>(raw_code));
    GLINTFX_CHECK(raw_ok == 0);
    GLINTFX_CHECK(raw_code == 109UL || raw_code == 232UL);

    const auto result = write_standard_handle(write_end.get(), one_byte_payload());
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().kind == standard_stream_error::broken_pipe);
    (void)std::fprintf(stderr, "win32_standard_stream_test: mapped os_code=%d\n",
                       result.error().os_code);
}

// Partner of open_pipe_delivers_every_byte_in_order_across_partial_writes (POSIX): a payload larger
// than the default pipe buffer, read back intact by a reader thread that owns the read end. It
// measures delivery of a large payload; it does NOT force or observe a partial WriteFile.
GLINTFX_TEST(win32_pipe_delivers_a_payload_larger_than_the_buffer_intact) {
    HANDLE read_raw = nullptr;
    HANDLE write_raw = nullptr;
    GLINTFX_CHECK(CreatePipe(&read_raw, &write_raw, nullptr, 0) != 0);
    const handle_owner read_end(read_raw);

    std::vector<std::byte> payload(std::size_t{200} * 1024);
    for (std::size_t i = 0; i < payload.size(); ++i) {
        payload[i] = static_cast<std::byte>(i % 251U);
    }
    std::vector<std::byte> received;
    received.reserve(payload.size());
    std::jthread reader([&received, handle = read_end.get()] {
        std::array<std::byte, 4096> chunk{};
        for (;;) {
            const auto capacity = static_cast<DWORD>(chunk.size());
            DWORD got = 0;
            const BOOL ok = ReadFile(handle, chunk.data(), capacity, &got, nullptr);
            if (ok == 0 || got == 0) {
                return;
            }
            received.insert(received.end(), chunk.begin(),
                            chunk.begin() + static_cast<std::ptrdiff_t>(got));
        }
    });

    // Declared after the reader on purpose: if a check throws, the write end closes first, the
    // reader sees the broken pipe, and the jthread destructor's join cannot block forever.
    handle_owner write_end(write_raw);
    const auto result = write_standard_handle(write_end.get(), payload);
    GLINTFX_CHECK(result.has_value());
    write_end.release_now();
    reader.join();
    GLINTFX_CHECK(received == payload);
}
