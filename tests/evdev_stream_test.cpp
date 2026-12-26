// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/evdev_stream.hpp"

// evdev_stream_test.cpp - EV-2 of GP-EVDEV. Fixtures are typed from the Linux kernel documentation
// (input/event-codes.html: the input_event layout and the KEY_*/ABS_*/SYN_* values;
// input/gamepad.html), never from the output of the implementation (GL-29; memory
// "teste copiado da implementacao"). Layout published by the docs for 64-bit Linux:
// timeval (s64 sec, s64 usec), u16 type, u16 code, s32 value = 24 bytes, little-endian.
// Values: EV_SYN=0, EV_KEY=1, EV_ABS=3, SYN_REPORT=0, SYN_MT_REPORT=2, SYN_DROPPED=3,
// KEY_A=30, KEY_B=48, BTN_SOUTH=0x130, ABS_X=0x00.
// The library allocates nothing: the test side owns the output (collector) and the helpers below
// drive the per-event API the way the EV-3 reader will.

using glintfx::decode_evdev_record;
using glintfx::evdev_abs_info;
using glintfx::evdev_device_port;
using glintfx::evdev_event;
using glintfx::evdev_key_bits;
using glintfx::evdev_layout;
using glintfx::evdev_record_count;
using glintfx::evdev_sink;
using glintfx::evdev_stream_reader;
using glintfx::gltfx_rslt;
using glintfx::normalize_evdev_axis;

namespace {

constexpr std::uint16_t kEvSyn = 0;
constexpr std::uint16_t kEvKey = 1;
constexpr std::uint16_t kEvAbs = 3;
constexpr std::uint16_t kSynReport = 0;
constexpr std::uint16_t kSynMtReport = 2;
constexpr std::uint16_t kSynDropped = 3;
constexpr std::uint16_t kKeyA = 30;
constexpr std::uint16_t kKeyB = 48;
constexpr std::uint16_t kBtnSouth = 0x130;
constexpr std::uint16_t kAbsX = 0x00;
constexpr std::uint16_t kAbsY = 0x01;

// Writes an unsigned value in little-endian at `offset`, one byte at a time (the test's own
// encoder, written from the layout above, not from the decoder).
void put_le(std::vector<std::byte> &out, std::size_t offset, std::uint64_t value, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        out[offset + i] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
    }
}

// One 24-byte struct input_event record.
void append_record(std::vector<std::byte> &out, std::uint64_t sec, std::uint64_t usec,
                   std::uint16_t type, std::uint16_t code, std::int32_t value) {
    const std::size_t base = out.size();
    out.resize(base + 24);
    put_le(out, base + 0, sec, 8);
    put_le(out, base + 8, usec, 8);
    put_le(out, base + 16, type, 2);
    put_le(out, base + 18, code, 2);
    put_le(out, base + 20, static_cast<std::uint32_t>(value), 4);
}

evdev_event ev(std::uint16_t type, std::uint16_t code, std::int32_t value) {
    evdev_event e;
    e.type = type;
    e.code = code;
    e.value = value;
    return e;
}

// Test-side storage for the events the reader emits.
struct collector {
    std::vector<evdev_event> items;

    static gltfx_rslt<void> push(void *context, const evdev_event &event) {
        static_cast<collector *>(context)->items.push_back(event);
        return gltfx_rslt<void>::ok();
    }

    [[nodiscard]] evdev_sink sink() { return evdev_sink{this, &collector::push}; }
};

// Decodes a whole buffer through the per-record API (count first, then one record at a time).
gltfx_rslt<void> decode_all(const std::vector<std::byte> &bytes, evdev_layout layout,
                            std::vector<evdev_event> &out) {
    const auto count = evdev_record_count(bytes.size(), layout);
    if (count.has_error()) {
        return gltfx_rslt<void>::err(count.err());
    }
    for (std::size_t i = 0; i < count.value(); ++i) {
        const auto record =
            decode_evdev_record(std::span<const std::byte>(bytes).subspan(i * 24, 24), layout);
        if (record.has_error()) {
            return gltfx_rslt<void>::err(record.err());
        }
        out.push_back(record.value());
    }
    return gltfx_rslt<void>::ok();
}

// Test-side storage whose sink fails on one chosen call (0-based, counted over every emit). A call
// that fails is not stored, as a sink that refused the event would not have delivered it.
struct flaky_collector {
    std::vector<evdev_event> items;
    int calls = 0;
    int fail_on = -1;

    static gltfx_rslt<void> push(void *context, const evdev_event &event) {
        auto *self = static_cast<flaky_collector *>(context);
        const int index = self->calls++;
        if (index == self->fail_on) {
            return gltfx_rslt<void>::err(
                glintfx::gltfx_err(glintfx::gltfx_err_code::platform_failure));
        }
        self->items.push_back(event);
        return gltfx_rslt<void>::ok();
    }

    [[nodiscard]] evdev_sink sink() { return evdev_sink{this, &flaky_collector::push}; }
};

// Feeds a list of events one by one, as the reader's caller does, into `out`.
template <typename Col>
gltfx_rslt<void> feed_all(evdev_stream_reader &reader, const std::vector<evdev_event> &input,
                          const evdev_device_port &port, Col &out) {
    for (const evdev_event &e : input) {
        const gltfx_rslt<void> r = reader.feed_event(e, port, out.sink());
        if (r.has_error()) {
            return r;
        }
    }
    return gltfx_rslt<void>::ok();
}

// Fake device: what the kernel would answer to EVIOCGKEY and EVIOCGABS. Test-only.
struct fake_device {
    evdev_key_bits keys{};
    // One value per ABS_* code, as EVIOCGABS(code) answers it: each axis has its own answer.
    std::array<std::int32_t, glintfx::kEvdevAbsCount> abs_values{};
    bool fail_keys = false;
    bool fail_abs = false;
    int key_reads = 0;
    int abs_reads = 0;

    void hold(std::uint16_t code) {
        const std::uint32_t bit = 1U << (static_cast<std::uint32_t>(code) % 8U);
        const std::size_t index = static_cast<std::size_t>(code) / 8U;
        keys.bytes[index] = static_cast<std::uint8_t>(keys.bytes[index] | bit);
    }

    void set_abs(std::uint16_t code, std::int32_t value) { abs_values.at(code) = value; }

    evdev_device_port port() {
        evdev_device_port p;
        p.read_keys = [this](evdev_key_bits &bits) -> gltfx_rslt<void> {
            ++key_reads;
            if (fail_keys) {
                return gltfx_rslt<void>::err(
                    glintfx::gltfx_err(glintfx::gltfx_err_code::platform_failure));
            }
            bits = keys;
            return gltfx_rslt<void>::ok();
        };
        p.read_abs = [this](std::uint16_t code) -> gltfx_rslt<evdev_abs_info> {
            ++abs_reads;
            if (fail_abs) {
                return gltfx_rslt<evdev_abs_info>::err(
                    glintfx::gltfx_err(glintfx::gltfx_err_code::platform_failure));
            }
            evdev_abs_info info;
            info.value = abs_values.at(code);
            info.minimum = -32768;
            info.maximum = 32767;
            info.flat = 0;
            return gltfx_rslt<evdev_abs_info>::ok(info);
        };
        return p;
    }
};

// Counts how many events of a given type/code/value the output carries.
int count_of(const std::vector<evdev_event> &out, std::uint16_t type, std::uint16_t code,
             std::int32_t value) {
    int n = 0;
    for (const evdev_event &e : out) {
        if (e.type == type && e.code == code && e.value == value) {
            ++n;
        }
    }
    return n;
}

} // namespace

// ---------- (a) decoding the bytes ----------

GLINTFX_TEST(decodes_one_record_little_endian_with_kernel_field_offsets) {
    std::vector<std::byte> bytes;
    append_record(bytes, 0x0102030405060708ULL, 0x1112131415161718ULL, kEvKey, kBtnSouth, 1);
    std::vector<evdev_event> out;
    const gltfx_rslt<void> rslt = decode_all(bytes, evdev_layout::linux_lp64_le, out);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(out.size() == 1);
    GLINTFX_CHECK(out[0].sec == 0x0102030405060708LL);
    GLINTFX_CHECK(out[0].usec == 0x1112131415161718LL);
    GLINTFX_CHECK(out[0].type == kEvKey);
    GLINTFX_CHECK(out[0].code == kBtnSouth);
    GLINTFX_CHECK(out[0].value == 1);
}

GLINTFX_TEST(decodes_negative_value_as_signed_s32) {
    std::vector<std::byte> bytes;
    append_record(bytes, 0, 0, kEvAbs, kAbsX, -1);
    append_record(bytes, 0, 0, kEvAbs, kAbsX, -32768);
    std::vector<evdev_event> out;
    const gltfx_rslt<void> rslt = decode_all(bytes, evdev_layout::linux_lp64_le, out);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(out.size() == 2);
    GLINTFX_CHECK(out[0].value == -1);
    GLINTFX_CHECK(out[1].value == -32768);
}

GLINTFX_TEST(refuses_a_size_that_is_not_a_multiple_of_24) {
    std::vector<std::byte> bytes;
    append_record(bytes, 0, 0, kEvKey, kKeyA, 1);
    bytes.push_back(std::byte{0});
    std::vector<evdev_event> out;
    const gltfx_rslt<void> rslt = decode_all(bytes, evdev_layout::linux_lp64_le, out);
    GLINTFX_CHECK(rslt.has_error());
    GLINTFX_CHECK(rslt.err().code() == glintfx::gltfx_err_code::parse_failure);
    GLINTFX_CHECK(rslt.err().rejected_value() == "size");
}

GLINTFX_TEST(refuses_a_known_32_bit_layout_by_name) {
    std::vector<std::byte> bytes;
    append_record(bytes, 0, 0, kEvKey, kKeyA, 1);
    std::vector<evdev_event> out;
    const gltfx_rslt<void> rslt = decode_all(bytes, evdev_layout::linux_ilp32_le, out);
    GLINTFX_CHECK(rslt.has_error());
    GLINTFX_CHECK(rslt.err().code() == glintfx::gltfx_err_code::unsupported);
    GLINTFX_CHECK(rslt.err().rejected_value() == "layout");
}

GLINTFX_TEST(empty_buffer_decodes_to_no_records) {
    const std::vector<std::byte> bytes{};
    std::vector<evdev_event> out;
    const gltfx_rslt<void> rslt = decode_all(bytes, evdev_layout::linux_lp64_le, out);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(out.empty());
}

// ---------- (b) E5: SYN_DROPPED ----------

GLINTFX_TEST(e5_events_inside_a_drop_are_discarded_until_syn_report) {
    // Red-first criterion: a press of KEY_B that arrives after SYN_DROPPED must not be emitted.
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvSyn, kSynDropped, 0), ev(kEvKey, kKeyB, 1),
                                            ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyB, 1) == 0);
}

GLINTFX_TEST(e5_syn_report_after_drop_releases_a_key_lost_in_the_drop) {
    // KEY_A pressed, then the release is lost in a drop. The device now says nothing is held.
    fake_device dev;
    evdev_stream_reader reader;
    collector first_col;
    collector second_col;
    const std::vector<evdev_event> first = {ev(kEvKey, kKeyA, 1), ev(kEvSyn, kSynReport, 0),
                                            ev(kEvSyn, kSynDropped, 0)};
    const gltfx_rslt<void> r1 = feed_all(reader, first, dev.port(), first_col);
    GLINTFX_CHECK(r1.has_value());
    GLINTFX_CHECK(reader.dropping());
    const std::vector<evdev_event> second = {ev(kEvKey, kKeyB, 1), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> r2 = feed_all(reader, second, dev.port(), second_col);
    GLINTFX_CHECK(r2.has_value());
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(count_of(second_col.items, kEvKey, kKeyA, 0) == 1);
    GLINTFX_CHECK(count_of(second_col.items, kEvKey, kKeyB, 1) == 0);
    GLINTFX_CHECK(dev.key_reads == 1);
}

GLINTFX_TEST(e5_resync_presses_a_key_held_during_the_drop) {
    fake_device dev;
    dev.hold(kBtnSouth);
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(count_of(col.items, kEvKey, kBtnSouth, 1) == 1);
    GLINTFX_CHECK(!col.items.empty());
    GLINTFX_CHECK(col.items.back().type == kEvSyn);
    GLINTFX_CHECK(col.items.back().code == kSynReport);
}

GLINTFX_TEST(e5_only_syn_report_ends_the_drop_not_other_syn_codes) {
    // SYN_MT_REPORT (2) is an EV_SYN too, but it must not end the drop.
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynMtReport, 0),
                                            ev(kEvKey, kKeyB, 1)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(reader.dropping());
    GLINTFX_CHECK(col.items.empty());
    GLINTFX_CHECK(dev.key_reads == 0);
}

GLINTFX_TEST(e5_drop_state_persists_across_feed_calls) {
    // The drop starts in one call and its SYN_REPORT arrives in the next: this case checks the
    // events in the second call are dropped, not passed through.
    fake_device dev;
    evdev_stream_reader reader;
    collector first_col;
    collector second_col;
    const std::vector<evdev_event> first = {ev(kEvSyn, kSynDropped, 0)};
    GLINTFX_CHECK(feed_all(reader, first, dev.port(), first_col).has_value());
    const std::vector<evdev_event> second = {ev(kEvAbs, kAbsX, 5), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, second, dev.port(), second_col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(count_of(second_col.items, kEvAbs, kAbsX, 5) == 0);
}

// F-1 (GL-35, review round 1, M9): a sink that fails in the middle of a resync must not make the
// retry emit again what was already delivered. Here the first key emit succeeds and the second
// fails; the retry must emit only what is left.
GLINTFX_TEST(e5_sink_failing_mid_key_resync_retry_emits_only_the_rest) {
    fake_device dev;
    dev.hold(kKeyA);
    dev.hold(kKeyB);
    dev.hold(kBtnSouth);
    evdev_stream_reader reader;
    flaky_collector col;
    col.fail_on = 1; // call 0 = KEY_A (delivered), call 1 = KEY_B (refused)
    const std::vector<evdev_event> drop = {ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> first = feed_all(reader, drop, dev.port(), col);
    GLINTFX_CHECK(first.has_error());
    GLINTFX_CHECK(first.err().code() == glintfx::gltfx_err_code::platform_failure);
    GLINTFX_CHECK(reader.dropping());
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyA, 1) == 1);
    col.fail_on = -1;
    const std::vector<evdev_event> retry = {ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> second = feed_all(reader, retry, dev.port(), col);
    GLINTFX_CHECK(second.has_value());
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyA, 1) == 1);
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyB, 1) == 1);
    GLINTFX_CHECK(count_of(col.items, kEvKey, kBtnSouth, 1) == 1);
    GLINTFX_CHECK(count_of(col.items, kEvSyn, kSynReport, 0) == 1);
}

// F-1 for axes: ABS_X and ABS_Y are both known before the drop and both changed during it, to
// distinct values (X=1234, Y=-777). The sink refuses the ABS_Y emit; the retry must re-emit ABS_Y
// only, not ABS_X again, and each axis must carry its own value.
GLINTFX_TEST(e5_sink_failing_mid_axis_resync_retry_emits_only_the_rest) {
    fake_device dev;
    evdev_stream_reader reader;
    flaky_collector col;
    const std::vector<evdev_event> learn = {ev(kEvAbs, kAbsX, 0), ev(kEvAbs, kAbsY, 0),
                                            ev(kEvSyn, kSynReport, 0)};
    GLINTFX_CHECK(feed_all(reader, learn, dev.port(), col).has_value());
    dev.set_abs(kAbsX, 1234);
    dev.set_abs(kAbsY, -777);
    // calls so far: 0..2. The resync emits ABS_X as call 3 and ABS_Y as call 4: refuse call 4.
    col.fail_on = 4;
    const std::vector<evdev_event> drop = {ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> first = feed_all(reader, drop, dev.port(), col);
    GLINTFX_CHECK(first.has_error());
    GLINTFX_CHECK(reader.dropping());
    col.fail_on = -1;
    const std::vector<evdev_event> retry = {ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> second = feed_all(reader, retry, dev.port(), col);
    GLINTFX_CHECK(second.has_value());
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(count_of(col.items, kEvAbs, kAbsX, 1234) == 1);
    GLINTFX_CHECK(count_of(col.items, kEvAbs, kAbsY, -777) == 1);
    GLINTFX_CHECK(count_of(col.items, kEvAbs, kAbsX, -777) == 0);
    GLINTFX_CHECK(count_of(col.items, kEvAbs, kAbsY, 1234) == 0);
    // Two reports in total: the one that closed the learn feed and the closing one of the resync.
    GLINTFX_CHECK(count_of(col.items, kEvSyn, kSynReport, 0) == 2);
}

// F-2: a failed EVIOCGABS during a resync is a named error and the drop stays open. Nothing is
// emitted before the read fails, so the retry after the device recovers emits the whole change.
GLINTFX_TEST(e5_failed_read_abs_during_resync_keeps_the_drop_open) {
    fake_device dev;
    evdev_stream_reader reader;
    collector learn_col;
    const std::vector<evdev_event> learn = {ev(kEvAbs, kAbsX, 0), ev(kEvSyn, kSynReport, 0)};
    GLINTFX_CHECK(feed_all(reader, learn, dev.port(), learn_col).has_value());
    dev.set_abs(kAbsX, 1234);
    dev.fail_abs = true;
    collector drop_col;
    const std::vector<evdev_event> drop = {ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> first = feed_all(reader, drop, dev.port(), drop_col);
    GLINTFX_CHECK(first.has_error());
    GLINTFX_CHECK(first.err().code() == glintfx::gltfx_err_code::platform_failure);
    GLINTFX_CHECK(reader.dropping());
    GLINTFX_CHECK(drop_col.items.empty());
    dev.fail_abs = false;
    collector retry_col;
    const std::vector<evdev_event> retry = {ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> second = feed_all(reader, retry, dev.port(), retry_col);
    GLINTFX_CHECK(second.has_value());
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(count_of(retry_col.items, kEvAbs, kAbsX, 1234) == 1);
}

GLINTFX_TEST(e5_failed_ioctl_returns_a_named_error_not_an_exception) {
    fake_device dev;
    dev.fail_keys = true;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_error());
    GLINTFX_CHECK(rslt.err().code() == glintfx::gltfx_err_code::platform_failure);
}

GLINTFX_TEST(e5_resync_rereads_a_seen_axis_and_emits_its_new_value) {
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> first = {ev(kEvAbs, kAbsX, 0), ev(kEvSyn, kSynReport, 0),
                                            ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynReport, 0)};
    dev.set_abs(kAbsX, 1234);
    const gltfx_rslt<void> rslt = feed_all(reader, first, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(dev.abs_reads == 1);
    GLINTFX_CHECK(count_of(col.items, kEvAbs, kAbsX, 1234) == 1);
}

// ---------- (c) E6: continuous axis normalised by absinfo ----------

GLINTFX_TEST(e6_endpoints_map_to_minus_one_plus_one_and_centre_to_zero) {
    evdev_abs_info info;
    info.minimum = 0;
    info.maximum = 255;
    info.flat = 0;
    const auto lo = normalize_evdev_axis(0, info);
    const auto hi = normalize_evdev_axis(255, info);
    const auto mid = normalize_evdev_axis(127, info); // 127 is 0.5 short of the centre 127.5
    GLINTFX_CHECK(lo.has_value() && hi.has_value() && mid.has_value());
    GLINTFX_CHECK(std::fabs(lo.value() + 1.0f) < 1e-6f);
    GLINTFX_CHECK(std::fabs(hi.value() - 1.0f) < 1e-6f);
    GLINTFX_CHECK(std::fabs(mid.value()) < 0.005f);
}

GLINTFX_TEST(e6_intermediate_values_are_continuous_not_rounded_to_a_cardinal) {
    evdev_abs_info info;
    info.minimum = 0;
    info.maximum = 255;
    info.flat = 0;
    // raw 64 -> (128 - 255) / 255 = -0.498039...: must stay there, not snap to -0.5, -1 or 0.
    const auto a = normalize_evdev_axis(64, info);
    GLINTFX_CHECK(a.has_value());
    GLINTFX_CHECK(std::fabs(a.value() - (-0.498039f)) < 1e-4f);
    // raw 128 -> +1/255, a tiny positive value that a rounding step would turn into 0.
    const auto b = normalize_evdev_axis(128, info);
    GLINTFX_CHECK(b.has_value());
    GLINTFX_CHECK(b.value() > 0.0f);
    GLINTFX_CHECK(std::fabs(b.value() - (1.0f / 255.0f)) < 1e-5f);
}

GLINTFX_TEST(e6_flat_zone_is_not_applied_by_the_library) {
    // flat = 15 around the centre 127.5 is the device's hint; the zone itself is the game's job.
    // raw 135 lies inside it, and must still come out non-zero.
    evdev_abs_info info;
    info.minimum = 0;
    info.maximum = 255;
    info.flat = 15;
    const auto r = normalize_evdev_axis(135, info);
    GLINTFX_CHECK(r.has_value());
    GLINTFX_CHECK(r.value() > 0.02f);
    GLINTFX_CHECK(std::fabs(r.value() - (7.5f / 127.5f)) < 1e-4f); // (135 - 127.5) / 127.5
}

GLINTFX_TEST(e6_range_with_maximum_not_above_minimum_is_refused_by_name) {
    evdev_abs_info info;
    info.minimum = 10;
    info.maximum = 10;
    const auto r = normalize_evdev_axis(10, info);
    GLINTFX_CHECK(r.has_error());
    GLINTFX_CHECK(r.err().rejected_value() == "absinfo");
}

// The full 32-bit range: the span is 2^32 - 1, which only fits in a wider type than int32. The
// endpoints must still land on -1 and +1 and the centre (raw 0, one half short of the true centre
// -0.5) on 0, with no overflow in the intermediate arithmetic.
GLINTFX_TEST(e6_full_int32_range_maps_its_endpoints_to_minus_and_plus_one) {
    evdev_abs_info info;
    info.minimum = std::numeric_limits<std::int32_t>::min();
    info.maximum = std::numeric_limits<std::int32_t>::max();
    info.flat = 0;
    const auto lo = normalize_evdev_axis(std::numeric_limits<std::int32_t>::min(), info);
    const auto hi = normalize_evdev_axis(std::numeric_limits<std::int32_t>::max(), info);
    const auto mid = normalize_evdev_axis(0, info);
    GLINTFX_CHECK(lo.has_value() && hi.has_value() && mid.has_value());
    GLINTFX_CHECK(std::fabs(lo.value() + 1.0f) < 1e-6f);
    GLINTFX_CHECK(std::fabs(hi.value() - 1.0f) < 1e-6f);
    GLINTFX_CHECK(std::fabs(mid.value()) < 1e-6f);
}

// A port callable that throws must come back as a named error, not cross the feed call.
GLINTFX_TEST(e10_throwing_port_becomes_a_named_error_not_an_exception) {
    evdev_device_port port;
    port.read_keys = [](evdev_key_bits &) -> gltfx_rslt<void> {
        throw std::runtime_error("ioctl callable threw");
    };
    port.read_abs = [](std::uint16_t) -> gltfx_rslt<evdev_abs_info> {
        return gltfx_rslt<evdev_abs_info>::ok(evdev_abs_info{});
    };
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, port, col);
    GLINTFX_CHECK(rslt.has_error());
    GLINTFX_CHECK(rslt.err().code() == glintfx::gltfx_err_code::platform_failure);
}

// ---------- (d) passthrough order and count (GL-35) ----------

GLINTFX_TEST(without_a_drop_events_pass_through_in_order_exactly_once) {
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvKey, kKeyA, 1), ev(kEvSyn, kSynReport, 0),
                                            ev(kEvKey, kKeyA, 0), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    const std::vector<evdev_event> &out = col.items;
    GLINTFX_CHECK(out.size() == 4);
    GLINTFX_CHECK(out[0].code == kKeyA && out[0].value == 1);
    GLINTFX_CHECK(out[1].type == kEvSyn);
    GLINTFX_CHECK(out[2].code == kKeyA && out[2].value == 0);
    GLINTFX_CHECK(out[3].type == kEvSyn);
    GLINTFX_CHECK(dev.key_reads == 0);
}

// ---------- (e) sink refusal outside a resync ----------

// A plain key press that the sink refuses is not delivered, so the reader must not record it as
// held. The next drop re-reads a device that holds nothing: no release may be emitted for a press
// the consumer never saw.
GLINTFX_TEST(sink_refusing_a_plain_key_is_not_recorded_as_held) {
    fake_device dev;
    evdev_stream_reader reader;
    flaky_collector col;
    col.fail_on = 0;
    const std::vector<evdev_event> press = {ev(kEvKey, kKeyA, 1)};
    const gltfx_rslt<void> first = feed_all(reader, press, dev.port(), col);
    GLINTFX_CHECK(first.has_error());
    GLINTFX_CHECK(first.err().code() == glintfx::gltfx_err_code::platform_failure);
    GLINTFX_CHECK(col.items.empty());
    GLINTFX_CHECK(!reader.dropping());
    col.fail_on = -1;
    const std::vector<evdev_event> drop = {ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> second = feed_all(reader, drop, dev.port(), col);
    GLINTFX_CHECK(second.has_value());
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyA, 0) == 0);
    GLINTFX_CHECK(count_of(col.items, kEvSyn, kSynReport, 0) == 1);
}

// ---------- (f) codes above the table bounds are ignored before the sink ----------

namespace {

// Counts every event of `type` and `code`, whatever its value.
int count_code(const std::vector<evdev_event> &out, std::uint16_t type, std::uint16_t code) {
    int n = 0;
    for (const evdev_event &e : out) {
        if (e.type == type && e.code == code) {
            ++n;
        }
    }
    return n;
}

} // namespace

// The key table has 768 codes (kEvdevKeyBitBytes * 8). Code 767 is the last valid one; 768 is out
// of range and must be ignored, never handed to the sink as an index (threat review item 3).
GLINTFX_TEST(f1_key_code_at_the_last_valid_index_is_delivered) {
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvKey, 767, 1)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(count_of(col.items, kEvKey, 767, 1) == 1);
}

GLINTFX_TEST(f2_key_code_768_is_ignored_before_the_sink) {
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvKey, 768, 1), ev(kEvKey, 0xFFFF, 1)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(col.items.empty());
    GLINTFX_CHECK(count_code(col.items, kEvKey, 768) == 0);
    GLINTFX_CHECK(count_code(col.items, kEvKey, 0xFFFF) == 0);
}

// The axis table has 64 codes (kEvdevAbsCount). ABS 63 is the last valid one; ABS 64 is ignored.
GLINTFX_TEST(f3_abs_code_at_the_last_valid_index_is_delivered) {
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvAbs, 63, 42)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(count_of(col.items, kEvAbs, 63, 42) == 1);
}

GLINTFX_TEST(f4_abs_code_64_is_ignored_before_the_sink) {
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvAbs, 64, 42), ev(kEvAbs, 0xFFFF, 42)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(col.items.empty());
    GLINTFX_CHECK(count_code(col.items, kEvAbs, 64) == 0);
    GLINTFX_CHECK(count_code(col.items, kEvAbs, 0xFFFF) == 0);
}

// An ignored out-of-range event is not a failure: the stream goes on, the valid neighbours are
// delivered, and the reader is not left dropping.
GLINTFX_TEST(f5_ignored_out_of_range_event_does_not_break_the_stream) {
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvKey, kKeyA, 1), ev(kEvKey, 768, 1),
                                            ev(kEvAbs, 64, 9), ev(kEvAbs, kAbsX, 5),
                                            ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyA, 1) == 1);
    GLINTFX_CHECK(count_of(col.items, kEvAbs, kAbsX, 5) == 1);
    GLINTFX_CHECK(count_code(col.items, kEvKey, 768) == 0);
    GLINTFX_CHECK(count_code(col.items, kEvAbs, 64) == 0);
    GLINTFX_CHECK(col.items.size() == 3);
}

// ---------- (g) hostile stream shapes of the GP-EVDEV review ----------

// KEY_A was delivered before the drop. The drop starts in the middle of the same frame, so KEY_B is
// discarded, and the device answer (KEY_A still held) must not repeat the press nor release it.
GLINTFX_TEST(g1_syn_dropped_mid_frame_does_not_repeat_the_key_already_delivered) {
    fake_device dev;
    dev.hold(kKeyA);
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvKey, kKeyA, 1), ev(kEvSyn, kSynDropped, 0),
                                            ev(kEvKey, kKeyB, 1), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyA, 1) == 1);
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyA, 0) == 0);
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyB, 1) == 0);
    GLINTFX_CHECK(count_of(col.items, kEvSyn, kSynReport, 0) == 1);
}

// Two SYN_DROPPED before one SYN_REPORT are one drop: the device is read once, at the SYN_REPORT.
GLINTFX_TEST(g2_two_syn_dropped_before_syn_report_are_one_drop_read_once) {
    fake_device dev;
    dev.hold(kBtnSouth);
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvSyn, kSynDropped, 0), ev(kEvKey, kKeyB, 1),
                                            ev(kEvSyn, kSynDropped, 0), ev(kEvKey, kKeyA, 1),
                                            ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(dev.key_reads == 1);
    GLINTFX_CHECK(count_of(col.items, kEvKey, kBtnSouth, 1) == 1);
    GLINTFX_CHECK(count_code(col.items, kEvKey, kKeyA) == 0);
    GLINTFX_CHECK(count_code(col.items, kEvKey, kKeyB) == 0);
    GLINTFX_CHECK(col.items.size() == 2);
}

// EV_REL (type 2) is neither a key nor an axis: it passes through once, in order, and its code (the
// number of KEY_A) must not set the key bitmap, or the resync would emit a release nobody held.
GLINTFX_TEST(g3_unknown_event_type_passes_once_and_does_not_touch_key_state) {
    constexpr std::uint16_t kEvRel = 2;
    fake_device dev;
    evdev_stream_reader reader;
    collector col;
    const std::vector<evdev_event> input = {ev(kEvRel, kKeyA, 1), ev(kEvSyn, kSynDropped, 0),
                                            ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> rslt = feed_all(reader, input, dev.port(), col);
    GLINTFX_CHECK(rslt.has_value());
    GLINTFX_CHECK(col.items.size() == 2);
    GLINTFX_CHECK(count_of(col.items, kEvRel, kKeyA, 1) == 1);
    GLINTFX_CHECK(count_code(col.items, kEvKey, kKeyA) == 0);
    GLINTFX_CHECK(col.items.back().type == kEvSyn && col.items.back().code == kSynReport);
}

// The sink refuses the closing SYN_REPORT of a resync. The drop stays open, and the retry
// emits only that report: the key delivered before the refusal is not delivered again.
GLINTFX_TEST(g4_sink_failing_on_the_closing_syn_report_retries_only_the_report) {
    fake_device dev;
    dev.hold(kKeyA);
    evdev_stream_reader reader;
    flaky_collector col;
    col.fail_on = 1; // call 0 = KEY_A press (delivered), call 1 = closing SYN_REPORT (refused)
    const std::vector<evdev_event> drop = {ev(kEvSyn, kSynDropped, 0), ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> first = feed_all(reader, drop, dev.port(), col);
    GLINTFX_CHECK(first.has_error());
    GLINTFX_CHECK(first.err().code() == glintfx::gltfx_err_code::platform_failure);
    GLINTFX_CHECK(reader.dropping());
    col.fail_on = -1;
    const std::vector<evdev_event> retry = {ev(kEvSyn, kSynReport, 0)};
    const gltfx_rslt<void> second = feed_all(reader, retry, dev.port(), col);
    GLINTFX_CHECK(second.has_value());
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(count_of(col.items, kEvKey, kKeyA, 1) == 1);
    GLINTFX_CHECK(count_of(col.items, kEvSyn, kSynReport, 0) == 1);
}

// A range whose minimum is INT32_MAX and maximum INT32_MIN: the span is negative and must be
// refused by name, not divided through (the guard is maximum <= minimum at the int32 limits).
GLINTFX_TEST(g5_range_with_minimum_above_maximum_at_int32_limits_is_refused_by_name) {
    evdev_abs_info info;
    info.minimum = std::numeric_limits<std::int32_t>::max();
    info.maximum = std::numeric_limits<std::int32_t>::min();
    const auto r = normalize_evdev_axis(0, info);
    GLINTFX_CHECK(r.has_error());
    GLINTFX_CHECK(r.err().rejected_value() == "absinfo");
}
