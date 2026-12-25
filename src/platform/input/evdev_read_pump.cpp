// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/evdev_read_pump.hpp"

#include <algorithm>
#include <cstddef>

// platform/input/evdev_read_pump.cpp - the pure read loop of GP-EVDEV-HOSTIL. The accumulator keeps
// the tail of a read that ends inside a struct input_event and completes it on the next read, so
// the decoder only ever sees whole records. The pump reads until the device would block or goes
// away, retries EINTR in place, and reports a removal as an event. No allocation (R3, rung 1).

namespace glintfx {

gltfx_rslt<void> evdev_record_accumulator::consume(std::span<const std::byte> chunk,
                                                   evdev_stream_reader &reader,
                                                   const evdev_device_port &port, evdev_sink sink) {
    std::size_t offset = 0;
    while (offset < chunk.size()) {
        const std::size_t want = kEvdevRecordBytes - m_count;
        const std::size_t take = std::min(want, chunk.size() - offset);
        for (std::size_t i = 0; i < take; ++i) {
            m_pending[m_count + i] = chunk[offset + i];
        }
        m_count += take;
        offset += take;
        if (m_count < kEvdevRecordBytes) {
            break; // the record is still incomplete; the rest of the chunk is consumed (all of it)
        }
        const gltfx_rslt<evdev_event> decoded =
            decode_evdev_record(std::span<const std::byte>(m_pending.data(), kEvdevRecordBytes),
                                evdev_layout::linux_lp64_le);
        m_count = 0;
        if (decoded.has_error()) {
            return gltfx_rslt<void>::err(decoded.err());
        }
        const gltfx_rslt<void> fed = reader.feed_event(decoded.value(), port, sink);
        if (fed.has_error()) {
            return fed;
        }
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
    std::array<std::byte, 256> buffer{};
    for (std::size_t attempt = 0; attempt < max_reads; ++attempt) {
        // The read is caller code: a throw from it becomes a named error here and does not cross
        // the API (GL-22), like a throw from the port or the sink.
        evdev_read_result r{};
        try {
            r = read(std::span<std::byte>(buffer));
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
        if (r.bytes > buffer.size()) {
            return gltfx_rslt<evdev_pump_status>::err(
                gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("bytes"));
        }
        const gltfx_rslt<void> consumed = accumulator.consume(
            std::span<const std::byte>(buffer.data(), r.bytes), reader, port, sink);
        if (consumed.has_error()) {
            return gltfx_rslt<evdev_pump_status>::err(consumed.err());
        }
    }
    return gltfx_rslt<evdev_pump_status>::ok(evdev_pump_status::more_pending);
}

} // namespace glintfx
