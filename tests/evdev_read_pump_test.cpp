// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/evdev_read_pump.hpp"

// evdev_read_pump_test.cpp - GP-EVDEV-HOSTIL, the pure read loop. Each hostile-input criterion of
// revisao-2312/3-seguranca.md section 5 (partial reads, EINTR, EAGAIN, ENODEV, EOF) has its own
// case. Fixtures are typed from the kernel layout (input_event: 24 bytes, little-endian, 64-bit),
// not from the implementation (GL-29). The test never touches a device (GL-09): the bytes come
// from a scripted read function.

using glintfx::evdev_device_port;
using glintfx::evdev_event;
using glintfx::evdev_io_error;
using glintfx::evdev_key_bits;
using glintfx::evdev_pump_status;
using glintfx::evdev_read_fn;
using glintfx::evdev_read_result;
using glintfx::evdev_record_accumulator;
using glintfx::evdev_sink;
using glintfx::evdev_stream_reader;
using glintfx::gltfx_rslt;

namespace {

constexpr std::uint16_t kEvKey = 1;
constexpr std::uint16_t kKeyA = 30;

void put_le(std::vector<std::byte> &out, std::size_t offset, std::uint64_t value, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        out[offset + i] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
    }
}

// One 24-byte struct input_event, encoded by the test from the kernel layout.
std::vector<std::byte> record(std::uint16_t type, std::uint16_t code, std::int32_t value) {
    std::vector<std::byte> out(24);
    put_le(out, 0, 0, 8);
    put_le(out, 8, 0, 8);
    put_le(out, 16, type, 2);
    put_le(out, 18, code, 2);
    put_le(out, 20, static_cast<std::uint32_t>(value), 4);
    return out;
}

void append(std::vector<std::byte> &to, const std::vector<std::byte> &from) {
    to.insert(to.end(), from.begin(), from.end());
}

struct collector {
    std::vector<evdev_event> items;
};

gltfx_rslt<void> collect(void *context, const evdev_event &event) {
    static_cast<collector *>(context)->items.push_back(event);
    return gltfx_rslt<void>::ok();
}

evdev_sink sink_for(collector &c) { return evdev_sink{&c, &collect}; }

evdev_device_port quiet_port() {
    evdev_device_port port;
    port.read_keys = [](evdev_key_bits &) { return gltfx_rslt<void>::ok(); };
    port.read_abs = [](std::uint16_t) {
        return gltfx_rslt<glintfx::evdev_abs_info>::ok(glintfx::evdev_abs_info{});
    };
    return port;
}

// Scripted read: hands out the queued results in order; after the script it reports would_block.
struct script {
    std::vector<evdev_read_result> steps;
    std::size_t calls = 0;
    std::vector<std::byte> bytes; // the bytes behind the successful steps, in order
    std::size_t cursor = 0;
};

evdev_read_fn scripted(script &s) {
    return [&s](std::span<std::byte> buffer) -> evdev_read_result {
        ++s.calls;
        if (s.steps.empty()) {
            return evdev_read_result{0, evdev_io_error::would_block};
        }
        evdev_read_result step = s.steps.front();
        s.steps.erase(s.steps.begin());
        if (step.error == evdev_io_error::none && step.bytes > buffer.size()) {
            // The scripted device never writes past the buffer it was given: a caller that hands
            // in less room than the script needs gets an I/O error, not a memory overrun.
            return evdev_read_result{0, evdev_io_error::other};
        }
        if (step.error == evdev_io_error::none) {
            for (std::size_t i = 0; i < step.bytes; ++i) {
                buffer[i] = s.bytes[s.cursor++];
            }
        }
        return step;
    };
}

evdev_read_result data(std::size_t n) { return evdev_read_result{n, evdev_io_error::none}; }
evdev_read_result fail(evdev_io_error e) { return evdev_read_result{0, e}; }

} // namespace

GLINTFX_TEST(partial_record_waits_for_its_tail_before_it_decodes) {
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const std::vector<std::byte> rec = record(kEvKey, kKeyA, 1);
    const auto head = std::span<const std::byte>(rec).first(10);
    const auto tail = std::span<const std::byte>(rec).subspan(10);
    GLINTFX_CHECK(acc.consume(head, reader, port, sink_for(col)).has_value());
    GLINTFX_CHECK(col.items.empty());
    GLINTFX_CHECK(acc.pending() == 10);
    GLINTFX_CHECK(acc.consume(tail, reader, port, sink_for(col)).has_value());
    GLINTFX_CHECK(col.items.size() == 1);
    GLINTFX_CHECK(col.items[0].code == kKeyA);
    GLINTFX_CHECK(acc.pending() == 0);
}

GLINTFX_TEST(read_ending_mid_second_record_keeps_only_its_head) {
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    std::vector<std::byte> two = record(kEvKey, kKeyA, 1);
    append(two, record(kEvKey, kKeyA, 0));
    // 34 bytes: one whole record and 10 bytes of the next one.
    GLINTFX_CHECK(
        acc.consume(std::span<const std::byte>(two).first(34), reader, port, sink_for(col))
            .has_value());
    GLINTFX_CHECK(col.items.size() == 1);
    GLINTFX_CHECK(acc.pending() == 10);
    GLINTFX_CHECK(
        acc.consume(std::span<const std::byte>(two).subspan(34), reader, port, sink_for(col))
            .has_value());
    GLINTFX_CHECK(col.items.size() == 2);
    GLINTFX_CHECK(col.items[1].value == 0);
    GLINTFX_CHECK(acc.pending() == 0);
}

GLINTFX_TEST(one_byte_at_a_time_decodes_the_same_record) {
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const std::vector<std::byte> rec = record(kEvKey, kKeyA, 1);
    for (std::size_t i = 0; i < rec.size(); ++i) {
        GLINTFX_CHECK(
            acc.consume(std::span<const std::byte>(rec).subspan(i, 1), reader, port, sink_for(col))
                .has_value());
        GLINTFX_CHECK(acc.pending() <= 23);
    }
    GLINTFX_CHECK(col.items.size() == 1);
    GLINTFX_CHECK(col.items[0].value == 1);
}

GLINTFX_TEST(pump_delivers_split_reads_and_stops_at_would_block) {
    script s;
    const std::vector<std::byte> rec = record(kEvKey, kKeyA, 1);
    s.bytes = rec;
    s.steps = {data(10), data(14), fail(evdev_io_error::would_block)};
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const auto r =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(r.has_value());
    GLINTFX_CHECK(r.value() == evdev_pump_status::drained);
    GLINTFX_CHECK(col.items.size() == 1);
    GLINTFX_CHECK(col.items[0].code == kKeyA);
    GLINTFX_CHECK(s.calls == 3);
}

GLINTFX_TEST(pump_retries_interrupted_read_in_place) {
    script s;
    s.bytes = record(kEvKey, kKeyA, 1);
    s.steps = {fail(evdev_io_error::interrupted), data(24), fail(evdev_io_error::would_block)};
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const auto r =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(r.has_value());
    GLINTFX_CHECK(r.value() == evdev_pump_status::drained);
    GLINTFX_CHECK(col.items.size() == 1);
    GLINTFX_CHECK(s.calls == 3);
}

GLINTFX_TEST(removed_device_is_an_event_not_a_failure_and_drops_the_tail) {
    script s;
    s.bytes = record(kEvKey, kKeyA, 1);
    s.steps = {data(10), fail(evdev_io_error::no_device)};
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const auto r =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(r.has_value());
    GLINTFX_CHECK(r.value() == evdev_pump_status::device_removed);
    GLINTFX_CHECK(acc.pending() == 0);
    GLINTFX_CHECK(col.items.empty());
    GLINTFX_CHECK(s.calls == 2);
}

GLINTFX_TEST(end_of_file_is_reported_as_a_removed_device) {
    script s;
    s.steps = {evdev_read_result{0, evdev_io_error::none}};
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const auto r =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(r.has_value());
    GLINTFX_CHECK(r.value() == evdev_pump_status::device_removed);
}

GLINTFX_TEST(other_read_error_is_a_named_io_failure) {
    script s;
    s.steps = {fail(evdev_io_error::other)};
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const auto r =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(r.has_error());
    GLINTFX_CHECK(r.err().code() == glintfx::gltfx_err_code::io_failure);
    GLINTFX_CHECK(r.err().rejected_value() == "read");
}

GLINTFX_TEST(empty_read_function_is_refused_as_invalid_argument) {
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const evdev_read_fn none;
    const auto r = glintfx::evdev_pump(none, acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(r.has_error());
    GLINTFX_CHECK(r.err().code() == glintfx::gltfx_err_code::invalid_argument);
}

GLINTFX_TEST(pump_stops_at_read_budget_and_reports_more_pending) {
    script s;
    for (int i = 0; i < 5; ++i) {
        append(s.bytes, record(kEvKey, kKeyA, i));
        s.steps.push_back(data(24));
    }
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const auto r =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)}, 3);
    GLINTFX_CHECK(r.has_value());
    GLINTFX_CHECK(r.value() == evdev_pump_status::more_pending);
    GLINTFX_CHECK(s.calls == 3);
    GLINTFX_CHECK(col.items.size() == 3);
}

GLINTFX_TEST(pump_counts_interrupted_reads_against_the_budget) {
    script s;
    s.steps.assign(5, fail(evdev_io_error::interrupted));
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const auto r =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)}, 3);
    GLINTFX_CHECK(r.has_value());
    GLINTFX_CHECK(r.value() == evdev_pump_status::more_pending);
    GLINTFX_CHECK(s.calls == 3);
    GLINTFX_CHECK(col.items.empty());
}

GLINTFX_TEST(pump_resumes_the_kept_tail_on_the_next_call) {
    script s;
    s.bytes = record(kEvKey, kKeyA, 1);
    s.steps = {data(10)};
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const auto first =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)}, 1);
    GLINTFX_CHECK(first.has_value());
    GLINTFX_CHECK(first.value() == evdev_pump_status::more_pending);
    GLINTFX_CHECK(col.items.empty());
    GLINTFX_CHECK(acc.pending() == 10);
    s.steps = {data(14), fail(evdev_io_error::would_block)};
    const auto second =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(second.has_value());
    GLINTFX_CHECK(second.value() == evdev_pump_status::drained);
    GLINTFX_CHECK(col.items.size() == 1);
    GLINTFX_CHECK(col.items[0].code == kKeyA);
    GLINTFX_CHECK(acc.pending() == 0);
}

GLINTFX_TEST(pump_refuses_a_zero_read_budget_before_reading) {
    script s;
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    const auto r =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)}, 0);
    GLINTFX_CHECK(r.has_error());
    GLINTFX_CHECK(r.err().code() == glintfx::gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(r.err().rejected_value() == "max_reads");
    GLINTFX_CHECK(s.calls == 0);
}

// A hostile device alternates SYN_DROPPED and SYN_REPORT inside one read. Each SYN_REPORT used to
// trigger a full re-read (EVIOCGKEY plus one EVIOCGABS per known axis), so one 240-byte read could
// cost many ioctls while max_reads counted only the reads. A pump call now spends at most one
// resync; the rest stays pending and runs at the start of the next call, so no state is lost.
GLINTFX_TEST(drop_storm_in_one_read_costs_at_most_one_resync_per_pump_call) {
    constexpr std::uint16_t kEvSyn = 0;
    constexpr std::uint16_t kSynReport = 0;
    constexpr std::uint16_t kSynDropped = 3;
    std::size_t key_reads = 0;
    evdev_device_port port = quiet_port();
    port.read_keys = [&key_reads](evdev_key_bits &) {
        ++key_reads;
        return gltfx_rslt<void>::ok();
    };
    script s;
    std::vector<std::byte> storm;
    for (int i = 0; i < 5; ++i) {
        append(storm, record(kEvSyn, kSynDropped, 0));
        append(storm, record(kEvSyn, kSynReport, 0));
    }
    s.bytes = storm;
    s.steps = {data(storm.size())};
    evdev_stream_reader reader;
    collector col;
    evdev_record_accumulator acc;
    // Five drop/report pairs in one read. Each pump call spends one resync: calls 1 to 4 stop with
    // more_pending, the rest of the read waiting in the window, and call 5 drains. Nothing is lost.
    const auto first =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(first.has_value());
    GLINTFX_CHECK(first.value() == evdev_pump_status::more_pending);
    GLINTFX_CHECK(key_reads == 1);
    GLINTFX_CHECK(reader.dropping());
    // Each later call starts with the deferred resync, before its first read. The device is quiet.
    for (std::size_t call = 2; call <= 4; ++call) {
        const auto next =
            glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
        GLINTFX_CHECK(next.has_value());
        GLINTFX_CHECK(next.value() == evdev_pump_status::more_pending);
        GLINTFX_CHECK(key_reads == call);
    }
    const auto last =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(last.has_value());
    GLINTFX_CHECK(last.value() == evdev_pump_status::drained);
    GLINTFX_CHECK(key_reads == 5);
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(!col.items.empty());
    GLINTFX_CHECK(col.items.back().type == kEvSyn);
    GLINTFX_CHECK(col.items.back().code == kSynReport);
}

namespace {

// A sink that refuses every event while `refuse` is set, so a test can fail one pass and recover on
// the next. The events it accepts are recorded in order.
struct flaky_collector {
    std::vector<evdev_event> items;
    bool refuse = false;
};

gltfx_rslt<void> collect_flaky(void *context, const evdev_event &event) {
    auto *c = static_cast<flaky_collector *>(context);
    if (c->refuse) {
        return gltfx_rslt<void>::err(glintfx::gltfx_err(glintfx::gltfx_err_code::platform_failure));
    }
    c->items.push_back(event);
    return gltfx_rslt<void>::ok();
}

evdev_sink flaky_sink_for(flaky_collector &c) { return evdev_sink{&c, &collect_flaky}; }

} // namespace

// The sink refuses the key release that a resync emits. The failed pump returns the error and the
// drop stays open. The device then goes quiet, so no later SYN_REPORT is guaranteed to come: the
// next pump must finish the re-read itself, or the key stays pressed.
GLINTFX_TEST(refused_release_during_resync_is_retried_by_the_next_pump) {
    constexpr std::uint16_t kEvSyn = 0;
    constexpr std::uint16_t kSynReport = 0;
    constexpr std::uint16_t kSynDropped = 3;
    evdev_device_port port = quiet_port(); // every key reads as released
    evdev_record_accumulator acc;
    evdev_stream_reader reader;
    flaky_collector col;

    script press;
    press.bytes = record(kEvKey, kKeyA, 1);
    press.steps = {data(24)};
    GLINTFX_CHECK(glintfx::evdev_pump(scripted(press), acc,
                                      glintfx::evdev_feed{reader, port, flaky_sink_for(col)})
                      .has_value());
    GLINTFX_CHECK(col.items.size() == 1);

    script drop;
    drop.bytes = record(kEvSyn, kSynDropped, 0);
    append(drop.bytes, record(kEvSyn, kSynReport, 0));
    drop.steps = {data(48)};
    col.refuse = true;
    const auto failed = glintfx::evdev_pump(scripted(drop), acc,
                                            glintfx::evdev_feed{reader, port, flaky_sink_for(col)});
    GLINTFX_CHECK(failed.has_error());
    GLINTFX_CHECK(reader.dropping());

    col.refuse = false;
    script quiet;
    const auto retry = glintfx::evdev_pump(scripted(quiet), acc,
                                           glintfx::evdev_feed{reader, port, flaky_sink_for(col)});
    GLINTFX_CHECK(retry.has_value());
    GLINTFX_CHECK(retry.value() == evdev_pump_status::drained);
    GLINTFX_CHECK(!reader.dropping());
    // The press, then the release the resync owes, then the closing report: nothing twice, in
    // order.
    GLINTFX_CHECK(col.items.size() == 3);
    GLINTFX_CHECK(col.items[1].type == kEvKey);
    GLINTFX_CHECK(col.items[1].code == kKeyA);
    GLINTFX_CHECK(col.items[1].value == 0);
    GLINTFX_CHECK(col.items.back().type == kEvSyn);
    GLINTFX_CHECK(col.items.back().code == kSynReport);
}

// A deferred re-read that the sink refuses is kept for the next pump: the drop stays open, and the
// closing report is delivered once the sink recovers. Guards the begin_pass retry path.
GLINTFX_TEST(refused_deferred_resync_stays_pending_until_the_sink_recovers) {
    constexpr std::uint16_t kEvSyn = 0;
    constexpr std::uint16_t kSynReport = 0;
    constexpr std::uint16_t kSynDropped = 3;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    evdev_stream_reader reader;
    flaky_collector col;
    script storm;
    for (int i = 0; i < 2; ++i) {
        append(storm.bytes, record(kEvSyn, kSynDropped, 0));
        append(storm.bytes, record(kEvSyn, kSynReport, 0));
    }
    storm.steps = {data(storm.bytes.size())};
    GLINTFX_CHECK(glintfx::evdev_pump(scripted(storm), acc,
                                      glintfx::evdev_feed{reader, port, flaky_sink_for(col)})
                      .has_value());
    GLINTFX_CHECK(reader.dropping()); // the second report is deferred

    col.refuse = true;
    script quiet;
    GLINTFX_CHECK(glintfx::evdev_pump(scripted(quiet), acc,
                                      glintfx::evdev_feed{reader, port, flaky_sink_for(col)})
                      .has_error());
    GLINTFX_CHECK(reader.dropping());

    col.refuse = false;
    GLINTFX_CHECK(glintfx::evdev_pump(scripted(quiet), acc,
                                      glintfx::evdev_feed{reader, port, flaky_sink_for(col)})
                      .has_value());
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(!col.items.empty());
    GLINTFX_CHECK(col.items.back().type == kEvSyn);
}

// The read function is caller code (std::function). A throw from it must not cross the pump: it
// comes back as platform_failure, the same as a sink or port throw (GL-22). The escape is caught
// here only so the failure is a recorded assertion and not a crashed test binary.
GLINTFX_TEST(throwing_read_comes_back_as_platform_failure) {
    evdev_record_accumulator acc;
    evdev_stream_reader reader;
    collector col;
    evdev_device_port port = quiet_port();
    const evdev_read_fn read = [](std::span<std::byte>) -> evdev_read_result {
        throw std::runtime_error("read function threw");
    };
    bool escaped = false;
    bool platform_failure = false;
    try {
        const auto r =
            glintfx::evdev_pump(read, acc, glintfx::evdev_feed{reader, port, sink_for(col)});
        platform_failure =
            r.has_error() && r.err().code() == glintfx::gltfx_err_code::platform_failure;
    } catch (...) {
        escaped = true;
    }
    GLINTFX_CHECK(!escaped);
    GLINTFX_CHECK(platform_failure);
}

// GP-EVDEV-PERDA: a record the sink refused is not lost. The window of the pump keeps every byte
// the kernel handed over until the reader has taken it, and the pump reads again only when that
// window is empty. The cases below script the sink, the read and the port; no device is touched
// (GL-09).
namespace {

constexpr std::uint16_t kKeyB = 48;
constexpr std::uint16_t kKeyC = 46;
constexpr std::uint16_t kKeyZ = 44;

// Refuses, once, the first event that matches type, code and value. Records the accepted ones.
struct refuse_once_collector {
    std::vector<evdev_event> items;
    std::uint16_t type = 0;
    std::uint16_t code = 0;
    std::int32_t value = 0;
    bool armed = false;
};

gltfx_rslt<void> collect_refuse_once(void *context, const evdev_event &event) {
    auto *c = static_cast<refuse_once_collector *>(context);
    if (c->armed && event.type == c->type && event.code == c->code && event.value == c->value) {
        c->armed = false;
        return gltfx_rslt<void>::err(glintfx::gltfx_err(glintfx::gltfx_err_code::platform_failure));
    }
    c->items.push_back(event);
    return gltfx_rslt<void>::ok();
}

evdev_sink refuse_once_sink_for(refuse_once_collector &c) {
    return evdev_sink{&c, &collect_refuse_once};
}

} // namespace

GLINTFX_TEST(refused_event_and_the_rest_of_the_read_arrive_next_call_in_order) {
    constexpr std::uint16_t kEvSyn = 0;
    constexpr std::uint16_t kSynReport = 0;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    evdev_stream_reader reader;
    refuse_once_collector col;
    col.type = kEvKey;
    col.code = kKeyB;
    col.value = 1;
    col.armed = true;

    script first;
    first.bytes = record(kEvKey, kKeyA, 1);
    append(first.bytes, record(kEvKey, kKeyB, 1));
    append(first.bytes, record(kEvSyn, kSynReport, 0));
    first.steps = {data(first.bytes.size())};
    const auto refused = glintfx::evdev_pump(
        scripted(first), acc, glintfx::evdev_feed{reader, port, refuse_once_sink_for(col)});
    GLINTFX_CHECK(refused.has_error());
    GLINTFX_CHECK(col.items.size() == 1);
    GLINTFX_CHECK(col.items[0].code == kKeyA);
    GLINTFX_CHECK(first.calls == 1);

    script second;
    second.bytes = record(kEvKey, kKeyC, 1);
    second.steps = {data(24)};
    const auto drained = glintfx::evdev_pump(
        scripted(second), acc, glintfx::evdev_feed{reader, port, refuse_once_sink_for(col)});
    GLINTFX_CHECK(drained.has_value());
    GLINTFX_CHECK(drained.value() == evdev_pump_status::drained);
    GLINTFX_CHECK(col.items.size() == 4);
    GLINTFX_CHECK(col.items[1].code == kKeyB);
    GLINTFX_CHECK(col.items[2].type == kEvSyn);
    GLINTFX_CHECK(col.items[3].code == kKeyC);
}

GLINTFX_TEST(permanent_refusal_never_reads_again_and_never_grows) {
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    evdev_stream_reader reader;
    flaky_collector col;
    col.refuse = true;

    script first;
    first.bytes = record(kEvKey, kKeyA, 1);
    first.steps = {data(24)};
    GLINTFX_CHECK(glintfx::evdev_pump(scripted(first), acc,
                                      glintfx::evdev_feed{reader, port, flaky_sink_for(col)})
                      .has_error());
    const std::size_t held = acc.buffered();
    GLINTFX_CHECK(held == 24);
    for (int i = 0; i < 2; ++i) {
        script again;
        GLINTFX_CHECK(glintfx::evdev_pump(scripted(again), acc,
                                          glintfx::evdev_feed{reader, port, flaky_sink_for(col)})
                          .has_error());
        GLINTFX_CHECK(again.calls == 0);
        GLINTFX_CHECK(acc.buffered() == held);
    }
    GLINTFX_CHECK(first.calls == 1);
    GLINTFX_CHECK(col.items.empty());
}

// The resync release is refused once. The closing SYN_REPORT that the read carried is taken by the
// failed call; the retry emits the release and the closing report once each.
GLINTFX_TEST(refused_resync_delivers_one_closing_report) {
    constexpr std::uint16_t kEvSyn = 0;
    constexpr std::uint16_t kSynReport = 0;
    constexpr std::uint16_t kSynDropped = 3;
    evdev_device_port port = quiet_port(); // every key reads as released
    evdev_record_accumulator acc;
    evdev_stream_reader reader;
    refuse_once_collector col;

    script press;
    press.bytes = record(kEvKey, kKeyA, 1);
    press.steps = {data(24)};
    GLINTFX_CHECK(glintfx::evdev_pump(scripted(press), acc,
                                      glintfx::evdev_feed{reader, port, refuse_once_sink_for(col)})
                      .has_value());

    col.type = kEvKey;
    col.code = kKeyA;
    col.value = 0;
    col.armed = true;
    script drop;
    drop.bytes = record(kEvSyn, kSynDropped, 0);
    append(drop.bytes, record(kEvSyn, kSynReport, 0));
    drop.steps = {data(48)};
    GLINTFX_CHECK(glintfx::evdev_pump(scripted(drop), acc,
                                      glintfx::evdev_feed{reader, port, refuse_once_sink_for(col)})
                      .has_error());
    GLINTFX_CHECK(reader.dropping());

    script quiet;
    const auto retry = glintfx::evdev_pump(
        scripted(quiet), acc, glintfx::evdev_feed{reader, port, refuse_once_sink_for(col)});
    GLINTFX_CHECK(retry.has_value());
    GLINTFX_CHECK(!reader.dropping());
    std::size_t releases = 0;
    std::size_t reports_after_release = 0;
    for (const evdev_event &e : col.items) {
        if (e.type == kEvKey && e.code == kKeyA && e.value == 0) {
            ++releases;
        } else if (releases > 0 && e.type == kEvSyn && e.code == kSynReport) {
            ++reports_after_release;
        }
    }
    GLINTFX_CHECK(releases == 1);
    GLINTFX_CHECK(reports_after_release == 1);
    GLINTFX_CHECK(col.items.size() == 3);
}

// Drop, report, drop, report, then press A and its report, all in one read. The second report is
// deferred by the budget, and the events after it must come after it, in order, and once each.
GLINTFX_TEST(events_after_a_deferred_resync_report_are_delivered_after_it) {
    constexpr std::uint16_t kEvSyn = 0;
    constexpr std::uint16_t kSynReport = 0;
    constexpr std::uint16_t kSynDropped = 3;
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    evdev_stream_reader reader;
    collector col;

    script s;
    append(s.bytes, record(kEvSyn, kSynDropped, 0));
    append(s.bytes, record(kEvSyn, kSynReport, 0));
    append(s.bytes, record(kEvSyn, kSynDropped, 0));
    append(s.bytes, record(kEvSyn, kSynReport, 0));
    append(s.bytes, record(kEvKey, kKeyA, 1));
    append(s.bytes, record(kEvSyn, kSynReport, 0));
    s.steps = {data(s.bytes.size())};
    const auto first =
        glintfx::evdev_pump(scripted(s), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(first.has_value());
    GLINTFX_CHECK(first.value() == evdev_pump_status::more_pending);
    GLINTFX_CHECK(s.calls == 1);

    script rest;
    rest.bytes = record(kEvKey, kKeyZ, 1);
    rest.steps = {data(24)};
    const auto second =
        glintfx::evdev_pump(scripted(rest), acc, glintfx::evdev_feed{reader, port, sink_for(col)});
    GLINTFX_CHECK(second.has_value());
    GLINTFX_CHECK(second.value() == evdev_pump_status::drained);
    GLINTFX_CHECK(!reader.dropping());
    GLINTFX_CHECK(col.items.size() == 5);
    GLINTFX_CHECK(col.items[0].type == kEvSyn && col.items[0].code == kSynReport);
    GLINTFX_CHECK(col.items[1].type == kEvSyn && col.items[1].code == kSynReport);
    GLINTFX_CHECK(col.items[2].type == kEvKey && col.items[2].code == kKeyA);
    GLINTFX_CHECK(col.items[3].type == kEvSyn && col.items[3].code == kSynReport);
    GLINTFX_CHECK(col.items[4].type == kEvKey && col.items[4].code == kKeyZ);
}

// A record refused before a partial tail keeps both: the refused record comes first on the next
// call, then the tail completes with the bytes of the next read.
GLINTFX_TEST(refused_record_before_a_partial_tail_keeps_both) {
    evdev_device_port port = quiet_port();
    evdev_record_accumulator acc;
    evdev_stream_reader reader;
    refuse_once_collector col;
    const std::vector<std::byte> rec2 = record(kEvKey, kKeyB, 1);
    const std::vector<std::byte> rec3 = record(kEvKey, kKeyC, 1);
    col.type = kEvKey;
    col.code = kKeyB;
    col.value = 1;
    col.armed = true;

    script first;
    first.bytes = record(kEvKey, kKeyA, 1);
    append(first.bytes, rec2);
    append(first.bytes, std::vector<std::byte>(rec3.begin(), rec3.begin() + 10));
    first.steps = {data(first.bytes.size())};
    GLINTFX_CHECK(glintfx::evdev_pump(scripted(first), acc,
                                      glintfx::evdev_feed{reader, port, refuse_once_sink_for(col)})
                      .has_error());
    GLINTFX_CHECK(col.items.size() == 1);

    script second;
    second.bytes.assign(rec3.begin() + 10, rec3.end());
    second.steps = {data(14)};
    const auto r = glintfx::evdev_pump(
        scripted(second), acc, glintfx::evdev_feed{reader, port, refuse_once_sink_for(col)});
    GLINTFX_CHECK(r.has_value());
    GLINTFX_CHECK(r.value() == evdev_pump_status::drained);
    GLINTFX_CHECK(second.calls == 2);
    GLINTFX_CHECK(col.items.size() == 3);
    GLINTFX_CHECK(col.items[1].code == kKeyB);
    GLINTFX_CHECK(col.items[2].code == kKeyC);
    GLINTFX_CHECK(acc.pending() == 0);
}
