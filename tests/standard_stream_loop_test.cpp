// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/standard_stream.hpp"

// standard_stream_loop_test.cpp - TEXTO-SAIDA-AVISA-FALHA, F1/F2 (GL-04: runs on every system).
// The partial-write loop of platform/standard_stream.hpp, driven by a scripted port. No OS call:
// the POSIX and the Win32 adapters both go through this same loop, so one run proves it on both.

namespace {

using glintfx::platform::standard_stream_attempt;
using glintfx::platform::standard_stream_error;
using glintfx::platform::standard_stream_failure;
using glintfx::platform::write_all;

// Each scripted step is either "takes N bytes" or "reports this failure". The port copies the bytes
// it takes into `sink`, so the test reads back what the loop really delivered, in order. A step
// past the end of the script reports io_failure, so a loop that keeps asking cannot hang the test.
class scripted_port {
  public:
    explicit scripted_port(std::vector<standard_stream_attempt> script)
        : script_(std::move(script)) {}

    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    [[nodiscard]] standard_stream_attempt write_some(std::span<const std::byte> rest) noexcept {
        ++calls_;
        if (next_ >= script_.size()) {
            return std::unexpected(standard_stream_failure{standard_stream_error::io_failure, -1});
        }
        const standard_stream_attempt step = script_[next_++];
        if (!step.has_value()) {
            return step;
        }
        const std::size_t taken = *step;
        const std::size_t copied = std::min(taken, rest.size());
        sink_.insert(sink_.end(), rest.begin(), rest.begin() + static_cast<std::ptrdiff_t>(copied));
        return taken;
    }

    [[nodiscard]] int calls() const noexcept { return calls_; }
    [[nodiscard]] const std::vector<std::byte> &sink() const noexcept { return sink_; }

  private:
    std::vector<standard_stream_attempt> script_;
    std::size_t next_ = 0;
    int calls_ = 0;
    std::vector<std::byte> sink_;
};

[[nodiscard]] std::span<const std::byte> payload() noexcept {
    static constexpr std::string_view text = "abcdefgh";
    return std::as_bytes(std::span<const char>(text.data(), text.size()));
}

} // namespace

GLINTFX_TEST(loop_assembles_partial_writes_in_order) {
    scripted_port port({std::size_t{3}, std::size_t{1}, std::size_t{4}});
    const auto result = write_all(port, payload());
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(port.calls() == 3);
    GLINTFX_CHECK(std::ranges::equal(port.sink(), payload()));
}

GLINTFX_TEST(loop_with_empty_payload_makes_no_attempt) {
    scripted_port port({});
    const auto result = write_all(port, std::span<const std::byte>{});
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(port.calls() == 0);
}

GLINTFX_TEST(loop_stops_at_a_zero_byte_attempt_without_spinning) {
    scripted_port port({std::size_t{0}, std::size_t{8}});
    const auto result = write_all(port, payload());
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().kind == standard_stream_error::io_failure);
    GLINTFX_CHECK(port.calls() == 1);
}

GLINTFX_TEST(loop_rejects_a_port_that_claims_more_than_it_was_given) {
    scripted_port port({std::size_t{100}});
    const auto result = write_all(port, payload());
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().kind == standard_stream_error::io_failure);
    GLINTFX_CHECK(port.calls() == 1);
}

GLINTFX_TEST(loop_reports_the_failure_kind_and_code_unchanged) {
    scripted_port port(
        {std::unexpected(standard_stream_failure{standard_stream_error::broken_pipe, 32})});
    const auto result = write_all(port, payload());
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().kind == standard_stream_error::broken_pipe);
    GLINTFX_CHECK(result.error().os_code == 32);
    GLINTFX_CHECK(port.calls() == 1);
}

GLINTFX_TEST(loop_keeps_the_bytes_taken_before_a_later_failure) {
    scripted_port port({std::size_t{2}, std::unexpected(standard_stream_failure{
                                            standard_stream_error::no_space, 28})});
    const auto result = write_all(port, payload());
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().kind == standard_stream_error::no_space);
    GLINTFX_CHECK(port.sink().size() == 2);
}
