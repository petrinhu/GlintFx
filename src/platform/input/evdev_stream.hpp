// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>

#include <glintfx/core/err.hpp>

// platform/input/evdev_stream.hpp - the PURE half of the evdev reader (GP-EVDEV, EV-2). It decodes
// the bytes of a Linux `struct input_event` stream (64-bit layout, little-endian, 24 bytes a
// record) and applies the kernel's SYN_DROPPED resynchronisation and the absinfo normalisation of
// a continuous axis. It never touches a device: the ioctl reads (EVIOCGKEY, EVIOCGABS) come in
// through evdev_device_port, which the caller fills (the real reader is EV-3). It never allocates:
// the caller owns the storage, and receives each output event through evdev_sink (GL-19; the
// allocation rule of docs/api-conventions.md R3, rung 1). No public API; internal to the platform
// layer. Every failure is a gltfx_rslt (GL-22).

namespace glintfx {

// struct input_event on a 64-bit Linux: timeval (two 8-byte fields), u16 type, u16 code, s32 value.
inline constexpr std::size_t kEvdevRecordBytes = 24;
// KEY_CNT = KEY_MAX + 1 = 0x300 bits (input-event-codes.h), so EVIOCGKEY fills 96 bytes.
inline constexpr std::size_t kEvdevKeyBitBytes = 96;
// ABS_CNT = ABS_MAX + 1 = 0x40 axes (input-event-codes.h).
inline constexpr std::uint16_t kEvdevAbsCount = 64;
// SYN_DROPPED re-reads (EVIOCGKEY plus EVIOCGABS per known axis) one read pass may spend. Counted
// in re-reads, not in read() calls: one 240-byte read can hold five drops (GP-EVDEV-HOSTIL).
inline constexpr std::size_t kEvdevResyncsPerPass = 1;

// Event types and codes, as published in input-event-codes.h.
inline constexpr std::uint16_t kEvdevEvSyn = 0;
inline constexpr std::uint16_t kEvdevEvKey = 1;
inline constexpr std::uint16_t kEvdevEvAbs = 3;
inline constexpr std::uint16_t kEvdevSynReport = 0;
inline constexpr std::uint16_t kEvdevSynDropped = 3;

// The record layouts this decoder knows. Only linux_lp64_le is decoded; the others are refused as
// unsupported (linux_ilp32_le is the 32-bit Linux layout, a different record size).
enum class evdev_layout : std::uint8_t {
    linux_lp64_le = 1,
    linux_ilp32_le = 2,
};

struct evdev_event {
    std::int64_t sec = 0;
    std::int64_t usec = 0;
    std::uint16_t type = 0;
    std::uint16_t code = 0;
    std::int32_t value = 0;
};

// The fields of struct input_absinfo that this header carries (value, minimum, maximum, flat). The
// reader itself uses only value; minimum, maximum and flat are carried for normalize_evdev_axis and
// for the game to read.
struct evdev_abs_info {
    std::int32_t value = 0;
    std::int32_t minimum = 0;
    std::int32_t maximum = 0;
    std::int32_t flat = 0;
};

struct evdev_key_bits {
    std::array<std::uint8_t, kEvdevKeyBitBytes> bytes{};
};

// The injected ioctl port. read_keys stands for EVIOCGKEY, read_abs(code) for EVIOCGABS(code).
// Both return a gltfx_rslt; an empty callable is refused as invalid_argument.
struct evdev_device_port {
    std::function<gltfx_rslt<void>(evdev_key_bits &)> read_keys;
    std::function<gltfx_rslt<evdev_abs_info>(std::uint16_t)> read_abs;
};

// Where each output event goes. The caller provides `emit`; a failure it returns is passed back
// unchanged by the reader, which then keeps its state as it was before that event.
struct evdev_sink {
    void *context = nullptr;
    gltfx_rslt<void> (*emit)(void *context, const evdev_event &event) = nullptr;
};

// The number of records in `byte_count` bytes. A count that is not a multiple of 24 is refused
// (parse_failure, rejected value "size"); a layout the decoder does not know is refused
// (unsupported, rejected value "layout"). No allocation.
[[nodiscard]] gltfx_rslt<std::size_t> evdev_record_count(std::size_t byte_count,
                                                         evdev_layout layout) noexcept;

// Decodes the record that starts at `record` (exactly kEvdevRecordBytes bytes, any alignment).
// Bytes are read one by one, little-endian; no reinterpret_cast. No allocation.
[[nodiscard]] gltfx_rslt<evdev_event> decode_evdev_record(std::span<const std::byte> record,
                                                          evdev_layout layout) noexcept;

// Stateful reader: keeps the key bitmap, the last value of each axis, and the SYN_DROPPED state
// across calls. feed_event() passes one event through, once, in order, except while dropping:
// a SYN_DROPPED starts the drop, every event is discarded until the next SYN_REPORT, and that
// SYN_REPORT re-reads the keys (EVIOCGKEY) and the known axes (EVIOCGABS) through the port. The
// sink then receives one EV_KEY per key whose state changed (so no button stays pressed), one
// EV_ABS per axis whose value changed, and a closing SYN_REPORT. The state is confirmed one event
// at a time: a key bit or an axis value is recorded only when the sink accepted its event. If the
// sink fails during a re-read, the drop stays open and the next SYN_REPORT retries, emitting only
// the events the sink has not yet accepted (no event is delivered twice).
//
// Known limitation F-A: the re-read covers only the axes the reader has already seen, that is the
// axes that carried an EV_ABS before the drop. An axis never seen before the drop is not re-read,
// so a change to it made during the drop is not reported. The reader is seeded with every axis at
// open time in GP-EVDEV EV-3, which closes this gap; until then the gap is declared here.
//
// Read-pass budget: once begin_pass() has run (evdev_pump calls it at the start of every pass), a
// pass spends at most kEvdevResyncsPerPass re-reads. A SYN_REPORT that would start a further one is
// deferred: the drop stays open, the report is remembered, and the next begin_pass() runs the
// deferred re-read before its first read. A reader that never saw begin_pass() keeps the unbounded
// behaviour above. A hostile device can therefore not turn one read into an unbounded number of
// ioctls (EVIOCGKEY and EVIOCGABS).
class evdev_stream_reader {
  public:
    [[nodiscard]] gltfx_rslt<void> feed_event(const evdev_event &event,
                                              const evdev_device_port &port, evdev_sink sink);

    // Starts a read pass: arms the per-pass budget, and runs a re-read deferred by the previous
    // pass first. A failure keeps the deferred re-read pending for the next call.
    [[nodiscard]] gltfx_rslt<void> begin_pass(const evdev_device_port &port, evdev_sink sink);

    [[nodiscard]] bool dropping() const noexcept { return m_dropping; }

    // True while a SYN_REPORT that closes a drop is deferred to the next pass (the budget is
    // spent).
    [[nodiscard]] bool deferred() const noexcept { return m_deferred; }

  private:
    // Runs the SYN_DROPPED re-read closed by `report` and, on success, ends the drop.
    [[nodiscard]] gltfx_rslt<void> close_drop(const evdev_device_port &port,
                                              const evdev_event &report, evdev_sink sink);

    bool m_dropping = false;
    evdev_key_bits m_keys{};
    std::array<std::optional<std::int32_t>, kEvdevAbsCount> m_abs{};
    bool m_capped = false;           // begin_pass() has run: the per-pass budget applies
    std::size_t m_resync_budget = 0; // re-reads still allowed in the current pass
    bool m_deferred = false;         // a SYN_REPORT closing a drop was deferred to the next pass
    evdev_event m_deferred_report{}; // that SYN_REPORT, the template of the re-read's events
};

// Normalises a raw axis value into [-1, 1] from its minimum and maximum (the centre maps to 0).
// The result is continuous: no rounding to a cardinal direction, and the flat zone is NOT applied
// here (it stays in evdev_abs_info for the game to read). A value outside [min, max] is clamped.
// A range with maximum <= minimum is refused (invalid_argument, rejected value "absinfo").
[[nodiscard]] gltfx_rslt<float> normalize_evdev_axis(std::int32_t raw,
                                                     const evdev_abs_info &info) noexcept;

} // namespace glintfx
