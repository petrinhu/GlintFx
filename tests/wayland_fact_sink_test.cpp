// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/wayland/input_fact_sink.hpp"

// wayland_fact_sink_test.cpp - WL-KEYBOARD atom 2 (ordem-wl-entrada.md
// section 2.1): the two function pointers the keyboard and pointer
// adapters use to hand facts and repeat changes to the core.

namespace {

struct sink_record {
    int deliveries = 0;
    std::uint32_t window = 0;
    glintfx::input_fact_kind kind{};
    int repeat_changes = 0;
    std::uint32_t rate_per_s = 0;
    std::int64_t delay_ns = -1;
};

void record_delivery(void *context, std::uint32_t window,
                     const glintfx::input_fact &fact) noexcept {
    auto *record = static_cast<sink_record *>(context);
    ++record->deliveries;
    record->window = window;
    record->kind = fact.kind;
}

void record_repeat(void *context, std::uint32_t rate_per_s,
                   glintfx::gltfx_duration delay) noexcept {
    auto *record = static_cast<sink_record *>(context);
    ++record->repeat_changes;
    record->rate_per_s = rate_per_s;
    record->delay_ns = delay.nanoseconds;
}

} // namespace

GLINTFX_TEST(delivery_passes_the_window_and_the_fact_kind_through) {
    sink_record record;
    const glintfx::platform::input_fact_sink sink{&record, &record_delivery, &record_repeat};
    glintfx::input_fact fact{};
    fact.kind = glintfx::input_fact_kind::key_pressed;

    sink.deliver(sink.context, 7, fact);

    GLINTFX_CHECK(record.deliveries == 1);
    GLINTFX_CHECK(record.window == 7);
    GLINTFX_CHECK(record.kind == glintfx::input_fact_kind::key_pressed);
}

GLINTFX_TEST(repeat_change_passes_the_rate_and_the_delay_through) {
    sink_record record;
    const glintfx::platform::input_fact_sink sink{&record, &record_delivery, &record_repeat};

    sink.repeat_changed(sink.context, 25, glintfx::gltfx_duration{600'000'000});

    GLINTFX_CHECK(record.repeat_changes == 1);
    GLINTFX_CHECK(record.rate_per_s == 25);
    GLINTFX_CHECK(record.delay_ns == 600'000'000);
}
