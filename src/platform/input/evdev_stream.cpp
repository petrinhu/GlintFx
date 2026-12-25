// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/evdev_stream.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

// platform/input/evdev_stream.cpp - the pure evdev decoder of GP-EVDEV EV-2. Three parts: the
// per-record decoder (little-endian, byte by byte), the SYN_DROPPED resync against the injected
// port, and the axis normalisation. No part allocates (docs/api-conventions.md R3, rung 1), and
// nothing here touches a device, so it compiles and runs on every system (GL-19).

namespace glintfx {

namespace {

using known_abs_array = std::array<std::optional<std::int32_t>, kEvdevAbsCount>;

std::uint64_t read_le(const std::byte *p, std::size_t n) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const auto byte = static_cast<std::uint64_t>(std::to_integer<std::uint8_t>(p[i]));
        value = value | (byte << (8U * i));
    }
    return value;
}

// Bit `code` of the key bitmap, as EVIOCGKEY lays it out: bit (code % 8) of byte (code / 8).
std::uint32_t key_mask(std::uint16_t code) { return 1U << (static_cast<std::uint32_t>(code) % 8U); }

bool key_bit(const evdev_key_bits &bits, std::uint16_t code) {
    const std::uint32_t byte = bits.bytes[static_cast<std::size_t>(code) / 8U];
    return (byte & key_mask(code)) != 0U;
}

void set_key_bit(evdev_key_bits &bits, std::uint16_t code, bool on) {
    const std::size_t index = static_cast<std::size_t>(code) / 8U;
    const std::uint32_t byte = bits.bytes[index];
    const std::uint32_t updated = on ? (byte | key_mask(code)) : (byte & ~key_mask(code));
    bits.bytes[index] = static_cast<std::uint8_t>(updated);
}

gltfx_rslt<void> emit_to(evdev_sink sink, const evdev_event &event) {
    return sink.emit(sink.context, event);
}

// Re-reads the keys and the known axes after a SYN_DROPPED, then emits the changes: one EV_KEY per
// key whose bit differs, one EV_ABS per known axis whose value differs, and the closing SYN_REPORT.
// Every read happens first. The known state is confirmed one event at a time: a key bit or an axis
// value is updated only after the sink has accepted the event that carries it. So if the sink
// fails in the middle, the state records exactly what was delivered, the drop stays open, and the
// retry emits only the rest (GL-35: no event delivered twice).
gltfx_rslt<void> resync(const evdev_device_port &port, evdev_key_bits &known_keys,
                        known_abs_array &known_abs, const evdev_event &closing_report,
                        evdev_sink sink) {
    evdev_key_bits fresh_keys{};
    const gltfx_rslt<void> keys = port.read_keys(fresh_keys);
    if (keys.has_error()) {
        return gltfx_rslt<void>::err(keys.err());
    }

    known_abs_array fresh_abs = known_abs;
    for (std::uint16_t code = 0; code < kEvdevAbsCount; ++code) {
        if (!known_abs[code].has_value()) {
            continue;
        }
        const gltfx_rslt<evdev_abs_info> info = port.read_abs(code);
        if (info.has_error()) {
            return gltfx_rslt<void>::err(info.err());
        }
        fresh_abs[code] = info.value().value;
    }

    for (std::uint16_t code = 0; code < kEvdevKeyBitBytes * 8; ++code) {
        const bool before = key_bit(known_keys, code);
        const bool now = key_bit(fresh_keys, code);
        if (before == now) {
            continue;
        }
        evdev_event e = closing_report;
        e.type = kEvdevEvKey;
        e.code = code;
        e.value = now ? 1 : 0;
        gltfx_rslt<void> emitted = emit_to(sink, e);
        if (emitted.has_error()) {
            return emitted;
        }
        set_key_bit(known_keys, code, now);
    }

    for (std::uint16_t code = 0; code < kEvdevAbsCount; ++code) {
        const std::optional<std::int32_t> before = known_abs[code];
        const std::optional<std::int32_t> now = fresh_abs[code];
        if (!before.has_value() || !now.has_value() || before.value() == now.value()) {
            continue;
        }
        evdev_event e = closing_report;
        e.type = kEvdevEvAbs;
        e.code = code;
        e.value = now.value();
        gltfx_rslt<void> emitted = emit_to(sink, e);
        if (emitted.has_error()) {
            return emitted;
        }
        known_abs[code] = now;
    }

    evdev_event report = closing_report;
    report.type = kEvdevEvSyn;
    report.code = kEvdevSynReport;
    report.value = 0;
    gltfx_rslt<void> closed = emit_to(sink, report);
    if (closed.has_error()) {
        return closed;
    }
    return gltfx_rslt<void>::ok();
}

} // namespace

gltfx_rslt<std::size_t> evdev_record_count(std::size_t byte_count, evdev_layout layout) noexcept {
    if (layout != evdev_layout::linux_lp64_le) {
        return gltfx_rslt<std::size_t>::err(
            gltfx_err(gltfx_err_code::unsupported).with_rejected_value("layout"));
    }
    if (byte_count % kEvdevRecordBytes != 0) {
        return gltfx_rslt<std::size_t>::err(
            gltfx_err(gltfx_err_code::parse_failure).with_rejected_value("size"));
    }
    return gltfx_rslt<std::size_t>::ok(byte_count / kEvdevRecordBytes);
}

gltfx_rslt<evdev_event> decode_evdev_record(std::span<const std::byte> record,
                                            evdev_layout layout) noexcept {
    if (layout != evdev_layout::linux_lp64_le) {
        return gltfx_rslt<evdev_event>::err(
            gltfx_err(gltfx_err_code::unsupported).with_rejected_value("layout"));
    }
    if (record.size() != kEvdevRecordBytes) {
        return gltfx_rslt<evdev_event>::err(
            gltfx_err(gltfx_err_code::parse_failure).with_rejected_value("size"));
    }
    const std::byte *p = record.data();
    evdev_event e;
    e.sec = static_cast<std::int64_t>(read_le(p + 0, 8));
    e.usec = static_cast<std::int64_t>(read_le(p + 8, 8));
    e.type = static_cast<std::uint16_t>(read_le(p + 16, 2));
    e.code = static_cast<std::uint16_t>(read_le(p + 18, 2));
    e.value = static_cast<std::int32_t>(static_cast<std::uint32_t>(read_le(p + 20, 4)));
    return gltfx_rslt<evdev_event>::ok(e);
}

gltfx_rslt<void> evdev_stream_reader::feed_event(const evdev_event &event,
                                                 const evdev_device_port &port, evdev_sink sink) {
    if (!port.read_keys || !port.read_abs) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("port"));
    }
    if (sink.emit == nullptr) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("sink"));
    }
    try {
        if (m_dropping) {
            // Inside a drop everything is discarded until the next SYN_REPORT, which ends it and
            // triggers the re-read. Any other EV_SYN code (SYN_MT_REPORT, ...) is discarded too.
            if (event.type == kEvdevEvSyn && event.code == kEvdevSynReport) {
                if (m_capped && m_resync_budget == 0) {
                    // This pass has spent its re-reads: the drop stays open and the next pass runs
                    // it.
                    m_deferred = true;
                    m_deferred_report = event;
                    return gltfx_rslt<void>::ok();
                }
                return close_drop(port, event, sink);
            }
            return gltfx_rslt<void>::ok();
        }
        if (event.type == kEvdevEvSyn && event.code == kEvdevSynDropped) {
            m_dropping = true;
            return gltfx_rslt<void>::ok();
        }
        // A code past the table bounds is ignored before it reaches the sink or the state: it is
        // never used as an index (threat review item 3). Valid codes are 0..767 for keys and
        // 0..63 for axes. Ignoring is not a failure, so the stream goes on.
        if (event.type == kEvdevEvKey && event.code >= kEvdevKeyBitBytes * 8) {
            return gltfx_rslt<void>::ok();
        }
        if (event.type == kEvdevEvAbs && event.code >= kEvdevAbsCount) {
            return gltfx_rslt<void>::ok();
        }
        gltfx_rslt<void> emitted = emit_to(sink, event);
        if (emitted.has_error()) {
            return emitted;
        }
        if (event.type == kEvdevEvKey) {
            set_key_bit(m_keys, event.code, event.value != 0);
        } else if (event.type == kEvdevEvAbs) {
            m_abs[event.code] = event.value;
        }
        return gltfx_rslt<void>::ok();
    } catch (...) {
        // The port and the sink are caller code: a throw from either becomes a named error here
        // and does not cross this function (GL-22).
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure));
    }
}

gltfx_rslt<void> evdev_stream_reader::close_drop(const evdev_device_port &port,
                                                 const evdev_event &report, evdev_sink sink) {
    if (m_capped) {
        --m_resync_budget; // the caller checked that the budget is not spent
    }
    gltfx_rslt<void> done = resync(port, m_keys, m_abs, report, sink);
    if (done.has_error()) {
        // The drop stays open and this report is kept: the next begin_pass finishes the re-read
        // even if the device never sends another SYN_REPORT. The state already confirmed is not
        // replayed.
        m_deferred = true;
        m_deferred_report = report;
        return done;
    }
    m_dropping = false;
    m_deferred = false;
    return gltfx_rslt<void>::ok();
}

gltfx_rslt<void> evdev_stream_reader::begin_pass(const evdev_device_port &port, evdev_sink sink) {
    if (!port.read_keys || !port.read_abs) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("port"));
    }
    if (sink.emit == nullptr) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("sink"));
    }
    m_capped = true;
    m_resync_budget = kEvdevResyncsPerPass;
    if (!m_deferred) {
        return gltfx_rslt<void>::ok();
    }
    // The deferred re-read runs before this pass reads anything, so a quiet device cannot keep the
    // held keys stale. The port and the sink are caller code: a throw becomes a named error
    // (GL-22).
    try {
        return close_drop(port, m_deferred_report, sink);
    } catch (...) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure));
    }
}

gltfx_rslt<float> normalize_evdev_axis(std::int32_t raw, const evdev_abs_info &info) noexcept {
    if (info.maximum <= info.minimum) {
        return gltfx_rslt<float>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("absinfo"));
    }
    const double lo = static_cast<double>(info.minimum);
    const double hi = static_cast<double>(info.maximum);
    const double centre = (lo + hi) / 2.0;
    const double half = (hi - lo) / 2.0;
    const double scaled = (static_cast<double>(raw) - centre) / half;
    const double clamped = std::clamp(scaled, -1.0, 1.0);
    return gltfx_rslt<float>::ok(static_cast<float>(clamped));
}

} // namespace glintfx
