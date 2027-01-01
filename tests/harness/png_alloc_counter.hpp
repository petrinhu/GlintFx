// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>

// png_alloc_counter.hpp - the allocation counter of the one-call PNG forms (IMG-PNG-LOAD:
// png_decode_owned_test and png_load_file_test; also stdin_bytes_alloc_probe and
// diag_no_alloc_test). The test executable
// replaces the global operator new and delete (png_alloc_counter.cpp, linked into those
// executables only): it counts the requests while the record is on, keeps their sizes in order, and
// can fail the Nth array request on purpose, so that a request that is not there cannot be mistaken
// for one that is. The counters are fixed-size: a request made by the counter itself never
// recurses.

namespace glintfx::test::png_alloc {

inline constexpr std::size_t k_max_logged = 64;

struct request_log {
    std::size_t sizes[k_max_logged]{};
    bool arrays[k_max_logged]{};
    std::size_t count = 0;
};

// Zeroes the counters and the log, sets the record on or off, and arms the failure of the
// `fail_nth_array`-th array request made while the record is on (1 = the first; 0 = none).
void start(std::size_t fail_nth_array) noexcept;
// As start(0), but the FIRST array request of exactly `size` bytes is refused.
void start_failing_size(std::size_t size) noexcept;
// As start(0), but the FIRST SCALAR request (operator new, not new[]) of exactly `size` bytes is
// refused. A std::vector<std::byte> is read through the scalar form, so the file read is this one.
void start_failing_scalar_size(std::size_t size) noexcept;
void stop() noexcept;

// Requests made while the record was on, in order.
request_log requests() noexcept;

// The array requests (operator new[]) in `log`, the forms P-62 names: the library's own scalar
// requests (the context of a refusal, a file read by a std::vector) are not counted here.
std::size_t array_count(const request_log &log) noexcept;
// Size of the k-th array request of `log` (0 when there is none).
std::size_t array_size(const request_log &log, std::size_t k) noexcept;
std::size_t array_deletes() noexcept;
std::size_t scalar_deletes() noexcept;

} // namespace glintfx::test::png_alloc
