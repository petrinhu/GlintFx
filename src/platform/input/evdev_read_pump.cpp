// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/evdev_read_pump.hpp"

#include <algorithm>
#include <cstddef>

// platform/input/evdev_read_pump.cpp - the pure read loop of GP-EVDEV-HOSTIL and GP-EVDEV-PERDA.
// The window holds what the kernel handed over until the reader takes it; a record the sink refused
// waits at the head of the window and is delivered first, once, on the next call. The pump reads
// only when the window holds no whole record, retries EINTR in place, and reports a removal as an
// event. No allocation (R3, rung 1).

namespace glintfx {

namespace {

// Refuses a pump call that could never make progress: no read to run, or no read budget.
gltfx_rslt<void> check_pump_args(const evdev_read_fn &read, std::size_t max_reads) {
    if (!read) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("read"));
    }
    if (max_reads == 0) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("max_reads"));
    }
    return gltfx_rslt<void>::ok();
}

// Reads one window: the accumulator's whole window goes to the caller's read. The read is caller
// code: a throw from it becomes a named error here and does not cross the API (GL-22), like a throw
// from the port or the sink.
gltfx_rslt<evdev_read_result> call_read(const evdev_read_fn &read,
                                        evdev_record_accumulator &accumulator) {
    const std::span<std::byte> window = accumulator.read_window();
    try {
        return gltfx_rslt<evdev_read_result>::ok(read(window));
    } catch (...) {
        return gltfx_rslt<evdev_read_result>::err(
            gltfx_err(gltfx_err_code::platform_failure).with_rejected_value("read"));
    }
}

// A deferred SYN_REPORT or a spent read budget ends the pump's pass before its next read.
bool stops_before_read(evdev_drain_outcome drained, std::size_t reads,
                       std::size_t max_reads) noexcept {
    return drained == evdev_drain_outcome::deferred || reads == max_reads;
}

using pump_rslt = gltfx_rslt<evdev_pump_status>;

// Reads until the device has no data now, goes away, or the read budget is spent. The window must
// already be drained (the caller ran drain() and got need_read before the first read). Emptying the
// window is not a read: it costs nothing against max_reads.
pump_rslt read_until_done(const evdev_read_fn &read, evdev_record_accumulator &accumulator,
                          evdev_feed &feed, std::size_t max_reads) {
    std::size_t reads = 0;
    for (;;) {
        const auto drained = accumulator.drain(feed.reader, feed.port, feed.sink);
        if (drained.has_error()) {
            return pump_rslt::err(drained.err());
        }
        if (stops_before_read(drained.value(), reads, max_reads)) {
            return pump_rslt::ok(evdev_pump_status::more_pending);
        }
        ++reads;
        const gltfx_rslt<evdev_read_result> got = call_read(read, accumulator);
        if (got.has_error()) {
            return pump_rslt::err(got.err());
        }
        const evdev_read_result r = got.value();
        if (r.error == evdev_io_error::interrupted) {
            continue; // EINTR: the same read, again, with nothing consumed
        }
        if (r.error == evdev_io_error::would_block) {
            return pump_rslt::ok(evdev_pump_status::drained);
        }
        // A real failure. Checked before end of file: a failed read also reports zero bytes.
        if (r.error == evdev_io_error::other) {
            return pump_rslt::err(
                gltfx_err(gltfx_err_code::io_failure).with_rejected_value("read"));
        }
        // ENODEV, or end of file: the device is gone. The kept tail can never be completed.
        if (r.error == evdev_io_error::no_device || r.bytes == 0) {
            accumulator.clear();
            return pump_rslt::ok(evdev_pump_status::device_removed);
        }
        if (r.bytes > kEvdevWindowBytes) {
            return pump_rslt::err(
                gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("bytes"));
        }
        accumulator.filled(r.bytes);
    }
}

} // namespace

gltfx_rslt<bool> evdev_record_accumulator::deliver(const std::byte *record, bool &taken,
                                                   evdev_feed &feed) {
    taken = false;
    const gltfx_rslt<evdev_event> decoded = decode_evdev_record(
        std::span<const std::byte>(record, kEvdevRecordBytes), evdev_layout::linux_lp64_le);
    if (decoded.has_error()) {
        return gltfx_rslt<bool>::err(decoded.err());
    }
    const bool was_deferred = feed.reader.deferred();
    const gltfx_rslt<void> fed = feed.reader.feed_event(decoded.value(), feed.port, feed.sink);
    if (fed.has_error()) {
        // A resync that the sink refused keeps its closing SYN_REPORT in the reader (m_deferred),
        // and the next pass runs it. That report now has one owner: the record is taken, and it
        // must not come back from the window as a second report (GP-EVDEV-PERDA, rule 4).
        taken = !was_deferred && feed.reader.deferred();
        return gltfx_rslt<bool>::err(fed.err());
    }
    taken = true;
    return gltfx_rslt<bool>::ok(!was_deferred && feed.reader.deferred());
}

gltfx_rslt<bool> evdev_record_accumulator::deliver_tail(evdev_feed &feed) {
    // A complete record in the tail: it came first and is still waiting for the reader.
    bool taken = false;
    const gltfx_rslt<bool> stop = deliver(m_pending.data(), taken, feed);
    if (taken) {
        m_count = 0;
    }
    return stop;
}

gltfx_rslt<bool> evdev_record_accumulator::deliver_head(evdev_feed &feed) {
    bool taken = false;
    const gltfx_rslt<bool> stop = deliver(m_window.data() + m_window_begin, taken, feed);
    if (taken) {
        m_window_begin += kEvdevRecordBytes;
    }
    return stop;
}

void evdev_record_accumulator::move_fragment_to_tail(std::size_t available) noexcept {
    // A fragment of a record the read ended inside: its bytes leave the window for the tail, so
    // the window empties and the next read can run (the tail completes from that read).
    const std::size_t take = std::min(kEvdevRecordBytes - m_count, available);
    std::copy_n(m_window.begin() + static_cast<std::ptrdiff_t>(m_window_begin), take,
                m_pending.begin() + static_cast<std::ptrdiff_t>(m_count));
    m_count += take;
    m_window_begin += take;
}

gltfx_rslt<evdev_drain_outcome> evdev_record_accumulator::drain(evdev_stream_reader &reader,
                                                                const evdev_device_port &port,
                                                                evdev_sink sink) {
    evdev_feed feed{reader, port, sink};
    for (;;) {
        if (m_count == kEvdevRecordBytes) {
            const gltfx_rslt<bool> stop = deliver_tail(feed);
            if (stop.has_error()) {
                return gltfx_rslt<evdev_drain_outcome>::err(stop.err());
            }
            if (stop.value()) {
                return gltfx_rslt<evdev_drain_outcome>::ok(evdev_drain_outcome::deferred);
            }
            continue;
        }
        const std::size_t available = m_window_end - m_window_begin;
        if (available == 0) {
            return gltfx_rslt<evdev_drain_outcome>::ok(evdev_drain_outcome::need_read);
        }
        if (m_count == 0 && available >= kEvdevRecordBytes) {
            const gltfx_rslt<bool> stop = deliver_head(feed);
            if (stop.has_error()) {
                return gltfx_rslt<evdev_drain_outcome>::err(stop.err());
            }
            if (stop.value()) {
                return gltfx_rslt<evdev_drain_outcome>::ok(evdev_drain_outcome::deferred);
            }
            continue;
        }
        move_fragment_to_tail(available);
    }
}

std::span<std::byte> evdev_record_accumulator::read_window() noexcept {
    m_window_begin = 0;
    m_window_end = 0;
    return std::span<std::byte>(m_window);
}

gltfx_rslt<void> evdev_record_accumulator::consume(std::span<const std::byte> chunk,
                                                   evdev_stream_reader &reader,
                                                   const evdev_device_port &port, evdev_sink sink) {
    if (buffered() != 0 || chunk.size() > kEvdevWindowBytes) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("chunk"));
    }
    const std::span<std::byte> window = read_window();
    std::copy(chunk.begin(), chunk.end(), window.begin());
    filled(chunk.size());
    const gltfx_rslt<evdev_drain_outcome> drained = drain(reader, port, sink);
    if (drained.has_error()) {
        return gltfx_rslt<void>::err(drained.err());
    }
    return gltfx_rslt<void>::ok();
}

gltfx_rslt<evdev_pump_status> evdev_pump(const evdev_read_fn &read,
                                         evdev_record_accumulator &accumulator,
                                         evdev_stream_reader &reader, const evdev_device_port &port,
                                         evdev_sink sink, std::size_t max_reads) {
    const gltfx_rslt<void> checked = check_pump_args(read, max_reads);
    if (checked.has_error()) {
        return gltfx_rslt<evdev_pump_status>::err(checked.err());
    }
    // Arms the resync budget of this pass and runs a re-read deferred by the previous one, before
    // the first read. The pass therefore costs at most one re-read, whatever the device sends.
    const gltfx_rslt<void> armed = reader.begin_pass(port, sink);
    if (armed.has_error()) {
        return gltfx_rslt<evdev_pump_status>::err(armed.err());
    }
    evdev_feed feed{reader, port, sink};
    return read_until_done(read, accumulator, feed, max_reads);
}

} // namespace glintfx
