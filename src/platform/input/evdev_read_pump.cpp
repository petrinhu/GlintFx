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

gltfx_rslt<bool> evdev_record_accumulator::deliver(const std::byte *record, bool &taken,
                                                   evdev_stream_reader &reader,
                                                   const evdev_device_port &port, evdev_sink sink) {
    taken = false;
    const gltfx_rslt<evdev_event> decoded = decode_evdev_record(
        std::span<const std::byte>(record, kEvdevRecordBytes), evdev_layout::linux_lp64_le);
    if (decoded.has_error()) {
        return gltfx_rslt<bool>::err(decoded.err());
    }
    const bool was_deferred = reader.deferred();
    const gltfx_rslt<void> fed = reader.feed_event(decoded.value(), port, sink);
    if (fed.has_error()) {
        // A resync that the sink refused keeps its closing SYN_REPORT in the reader (m_deferred),
        // and the next pass runs it. That report now has one owner: the record is taken, and it
        // must not come back from the window as a second report (GP-EVDEV-PERDA, rule 4).
        taken = !was_deferred && reader.deferred();
        return gltfx_rslt<bool>::err(fed.err());
    }
    taken = true;
    return gltfx_rslt<bool>::ok(!was_deferred && reader.deferred());
}

gltfx_rslt<evdev_drain_outcome> evdev_record_accumulator::drain(evdev_stream_reader &reader,
                                                                const evdev_device_port &port,
                                                                evdev_sink sink) {
    for (;;) {
        if (m_count == kEvdevRecordBytes) {
            // A complete record in the tail: it came first and is still waiting for the reader.
            bool taken = false;
            const gltfx_rslt<bool> stop = deliver(m_pending.data(), taken, reader, port, sink);
            if (taken) {
                m_count = 0;
            }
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
            bool taken = false;
            const gltfx_rslt<bool> stop =
                deliver(m_window.data() + m_window_begin, taken, reader, port, sink);
            if (taken) {
                m_window_begin += kEvdevRecordBytes;
            }
            if (stop.has_error()) {
                return gltfx_rslt<evdev_drain_outcome>::err(stop.err());
            }
            if (stop.value()) {
                return gltfx_rslt<evdev_drain_outcome>::ok(evdev_drain_outcome::deferred);
            }
            continue;
        }
        // A fragment of a record the read ended inside: its bytes leave the window for the tail, so
        // the window empties and the next read can run (the tail completes from that read).
        const std::size_t take = std::min(kEvdevRecordBytes - m_count, available);
        std::copy_n(m_window.begin() + static_cast<std::ptrdiff_t>(m_window_begin), take,
                    m_pending.begin() + static_cast<std::ptrdiff_t>(m_count));
        m_count += take;
        m_window_begin += take;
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
    if (!read) {
        return gltfx_rslt<evdev_pump_status>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("read"));
    }
    if (max_reads == 0) {
        return gltfx_rslt<evdev_pump_status>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("max_reads"));
    }
    // Arms the resync budget of this pass and runs a re-read deferred by the previous one, before
    // the first read. The pass therefore costs at most one re-read, whatever the device sends.
    const gltfx_rslt<void> armed = reader.begin_pass(port, sink);
    if (armed.has_error()) {
        return gltfx_rslt<evdev_pump_status>::err(armed.err());
    }
    std::size_t reads = 0;
    for (;;) {
        // Emptying the window is not a read: it costs nothing against max_reads.
        const gltfx_rslt<evdev_drain_outcome> drained = accumulator.drain(reader, port, sink);
        if (drained.has_error()) {
            return gltfx_rslt<evdev_pump_status>::err(drained.err());
        }
        if (drained.value() == evdev_drain_outcome::deferred) {
            return gltfx_rslt<evdev_pump_status>::ok(evdev_pump_status::more_pending);
        }
        if (reads == max_reads) {
            return gltfx_rslt<evdev_pump_status>::ok(evdev_pump_status::more_pending);
        }
        ++reads;
        const std::span<std::byte> window = accumulator.read_window();
        // The read is caller code: a throw from it becomes a named error here and does not cross
        // the API (GL-22), like a throw from the port or the sink.
        evdev_read_result r{};
        try {
            r = read(window);
        } catch (...) {
            return gltfx_rslt<evdev_pump_status>::err(
                gltfx_err(gltfx_err_code::platform_failure).with_rejected_value("read"));
        }
        if (r.error == evdev_io_error::interrupted) {
            continue; // EINTR: the same read, again, with nothing consumed
        }
        if (r.error == evdev_io_error::would_block) {
            return gltfx_rslt<evdev_pump_status>::ok(evdev_pump_status::drained);
        }
        if (r.error == evdev_io_error::other) {
            // A real failure. Checked before end of file: a failed read also reports zero bytes.
            return gltfx_rslt<evdev_pump_status>::err(
                gltfx_err(gltfx_err_code::io_failure).with_rejected_value("read"));
        }
        if (r.error == evdev_io_error::no_device || r.bytes == 0) {
            // ENODEV, or end of file: the device is gone. The kept tail can never be completed.
            accumulator.clear();
            return gltfx_rslt<evdev_pump_status>::ok(evdev_pump_status::device_removed);
        }
        if (r.bytes > window.size()) {
            return gltfx_rslt<evdev_pump_status>::err(
                gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("bytes"));
        }
        accumulator.filled(r.bytes);
    }
}

} // namespace glintfx
