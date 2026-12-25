// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>

#include "platform/input/evdev_stream.hpp"
#include <glintfx/core/err.hpp>

// platform/input/evdev_read_pump.hpp - the PURE half of the evdev read loop (GP-EVDEV EV-3 items
// for hostile input: partial reads, EINTR, EAGAIN, ENODEV). It knows nothing about file
// descriptors or errno: the OS adapter (evdev_device_posix) maps each failed read to an
// evdev_io_error before it reaches this code (GL-19). Nothing here allocates (api-conventions R3).
// Every failure is a gltfx_rslt (GL-22).

namespace glintfx {

// What a failed read means, as classified by the OS adapter.
enum class evdev_io_error : std::uint8_t {
    none = 0,
    interrupted = 1, // EINTR: retry the same read
    would_block = 2, // EAGAIN: no data now; the device is still there
    no_device = 3,   // ENODEV, or end of file: the device went away. An event, not a failure
    other = 4,       // anything else: a real I/O failure
};

struct evdev_read_result {
    std::size_t bytes = 0;
    evdev_io_error error = evdev_io_error::none;
};

// Reads into `buffer` and reports how many bytes arrived, or why none did.
using evdev_read_fn = std::function<evdev_read_result(std::span<std::byte> buffer)>;

// Bytes that arrived but do not yet make a whole struct input_event. A read may end in the middle
// of a record; the tail waits here for the next read. At most kEvdevRecordBytes - 1 are kept.
class evdev_record_accumulator {
  public:
    // Appends `chunk` and decodes every record it completes, in order, through the reader. A
    // failure from the reader or the sink stops the call and is returned.
    [[nodiscard]] gltfx_rslt<void> consume(std::span<const std::byte> chunk,
                                           evdev_stream_reader &reader,
                                           const evdev_device_port &port, evdev_sink sink);

    // Drops the bytes kept for a record that will never be completed (device removed).
    void clear() noexcept { m_count = 0; }

    [[nodiscard]] std::size_t pending() const noexcept { return m_count; }

    // Bytes read from the device and not yet taken by the reader (the read window).
    [[nodiscard]] std::size_t buffered() const noexcept { return m_window_end - m_window_begin; }

  private:
    std::array<std::byte, kEvdevRecordBytes> m_pending{};
    std::size_t m_count = 0;
    std::size_t m_window_begin = 0; // read window: bytes [begin, end) are read and not yet taken
    std::size_t m_window_end = 0;
};

enum class evdev_pump_status : std::uint8_t {
    drained = 0,        // the read would block: no more data for now
    device_removed = 1, // the device went away: stop reading it, and the caller decides the rest
    more_pending = 2,   // the read budget ran out: the device is still there and may hold more data
};

// Default read budget of one evdev_pump call: every read attempt counts, EINTR included.
inline constexpr std::size_t kEvdevPumpMaxReads = 64;

// Reads until the device has no data now, goes away, or the read budget is spent. EINTR is retried
// in place, but each attempt counts against max_reads. A removal is reported as device_removed,
// not as an error; the pending partial record is dropped. With more_pending, the rest stays in the
// kernel queue and the kept tail stays in the accumulator: call again on the next frame, without
// waiting for the descriptor to become readable (an edge-triggered epoll gives no new signal for
// data that was already there). max_reads == 0 is refused as invalid_argument with rejected value
// "max_reads". A real I/O failure is returned as io_failure with rejected value "read".
// Each call spends at most one SYN_DROPPED re-read (kEvdevResyncsPerPass), counted in re-reads and
// not in reads: a deferred re-read runs first, at the start of the call, and the rest waits for the
// next call (GP-EVDEV-HOSTIL). A failure of that re-read is returned like any other.
[[nodiscard]] gltfx_rslt<evdev_pump_status>
evdev_pump(const evdev_read_fn &read, evdev_record_accumulator &accumulator,
           evdev_stream_reader &reader, const evdev_device_port &port, evdev_sink sink,
           std::size_t max_reads = kEvdevPumpMaxReads);

} // namespace glintfx
