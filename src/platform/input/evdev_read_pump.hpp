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

// The read window of the pump: the bytes one read may hand over. Fixed, never grows
// (api-conventions R3, rung 1). It is the size the pump has always read into.
inline constexpr std::size_t kEvdevWindowBytes = 256;

// What drain() stopped at. need_read: every byte read so far is taken, the next read may run.
// deferred: the reader deferred a SYN_REPORT to the next pass; the rest stays in the window and the
// caller must not read.
enum class evdev_drain_outcome : std::uint8_t {
    need_read = 0,
    deferred = 1,
};

// Where the records of a read go: the reader that interprets them, the port it asks for key and
// axis state, and the sink that receives the events. Grouped so the helpers take one feed, not
// three.
struct evdev_feed {
    evdev_stream_reader &reader;
    const evdev_device_port &port;
    evdev_sink sink;
};

// The window of bytes read from the device and not yet taken by the reader, plus the tail of a
// record that a read ended inside (at most kEvdevRecordBytes - 1 bytes). A record leaves the window
// only when the reader has taken it: the sink accepted it, a rule discarded it, or the reader
// deferred it. A record the sink refused stays at the head and comes first on the next call.
// Nothing is read again while the window holds a whole record (GP-EVDEV-PERDA).
class evdev_record_accumulator {
  public:
    // Appends `chunk` to an empty window and drains it. Refused as invalid_argument (rejected value
    // "chunk") when the window still holds bytes or `chunk` is larger than the window.
    [[nodiscard]] gltfx_rslt<void> consume(std::span<const std::byte> chunk,
                                           evdev_stream_reader &reader,
                                           const evdev_device_port &port, evdev_sink sink);

    // Delivers the whole records in the window, in order, through the reader, and moves a fragment
    // at the end of the window into the tail. Stops at a deferred SYN_REPORT (deferred) or when the
    // window has no whole record left (need_read). Used by evdev_pump.
    [[nodiscard]] gltfx_rslt<evdev_drain_outcome>
    drain(evdev_stream_reader &reader, const evdev_device_port &port, evdev_sink sink);

    // The whole window, empty, for the next read. Call only when drain() returned need_read.
    [[nodiscard]] std::span<std::byte> read_window() noexcept;

    // Marks the first `bytes` bytes of the window, read by the last read, as ready to drain.
    void filled(std::size_t bytes) noexcept { m_window_end = bytes; }

    // Drops the bytes kept for a record that will never be completed (device removed).
    void clear() noexcept {
        m_count = 0;
        m_window_begin = 0;
        m_window_end = 0;
    }

    [[nodiscard]] std::size_t pending() const noexcept { return m_count; }

    // Bytes read from the device and not yet taken by the reader (the read window).
    [[nodiscard]] std::size_t buffered() const noexcept { return m_window_end - m_window_begin; }

  private:
    // Feeds the record at `record` (kEvdevRecordBytes bytes) to the reader. `taken` says whether
    // the record leaves the window; the result is true when the reader deferred a SYN_REPORT with
    // it.
    [[nodiscard]] gltfx_rslt<bool> deliver(const std::byte *record, bool &taken, evdev_feed &feed);

    // Delivers the whole record kept in the tail; true when the reader deferred its SYN_REPORT.
    [[nodiscard]] gltfx_rslt<bool> deliver_tail(evdev_feed &feed);

    // Delivers the whole record at the head of the window; true when the reader deferred it.
    [[nodiscard]] gltfx_rslt<bool> deliver_head(evdev_feed &feed);

    // Moves the fragment at the head of the window (at most `available` bytes) into the tail.
    void move_fragment_to_tail(std::size_t available) noexcept;

    std::array<std::byte, kEvdevRecordBytes> m_pending{};
    std::size_t m_count = 0;
    std::array<std::byte, kEvdevWindowBytes> m_window{};
    std::size_t m_window_begin = 0; // bytes [begin, end) were read and are not yet taken
    std::size_t m_window_end = 0;
};

enum class evdev_pump_status : std::uint8_t {
    drained = 0,        // the read would block: no more data for now
    device_removed = 1, // the device went away: stop reading it, and the caller decides the rest
    more_pending = 2,   // the read budget ran out: the device is still there and may hold more data
};

// Default read budget of one evdev_pump call: every read attempt counts, EINTR included.
inline constexpr std::size_t kEvdevPumpMaxReads = 64;

// Empties the window of the pump first, without spending the read budget: a record the sink refused
// is delivered first, once, and a read runs only when the window holds no whole record. A deferred
// SYN_REPORT stops the call as more_pending, with the rest left in the window (GP-EVDEV-PERDA).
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
[[nodiscard]] gltfx_rslt<evdev_pump_status> evdev_pump(const evdev_read_fn &read,
                                                       evdev_record_accumulator &accumulator,
                                                       const evdev_feed &feed,
                                                       std::size_t max_reads = kEvdevPumpMaxReads);

} // namespace glintfx
