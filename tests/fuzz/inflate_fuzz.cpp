// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
//
// inflate_fuzz.cpp - IMG-FUZZ, commit 1 (D-WP1-0227 (2)): libFuzzer target over the internal
// inflate (src/compression), with the fixed output ceiling of the inflate kit test (65536 bytes).
// Each input runs as raw deflate and as a zlib envelope, with the Adler-32 compared. Rules: the
// verdict is one of the inflate's states, nothing is written or taken past its buffers, a refusal
// names its rule, and the work stays within the general ceiling of D-WP1-0061. A broken rule stops
// the process with __builtin_trap() after naming it on stderr.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <span>
#include <vector>

#include "compression/inflate_begin.hpp"
#include "compression/inflate_machine.hpp"
#include "compression/inflate_state.hpp"

namespace {

using glintfx::compression::detail::inflate_begin;
using glintfx::compression::detail::inflate_refusal;
using glintfx::compression::detail::inflate_result;
using glintfx::compression::detail::inflate_run;
using glintfx::compression::detail::inflate_state;
using glintfx::compression::detail::inflate_status;
using glintfx::compression::detail::inflate_work;
using glintfx::compression::detail::k_inflate_table_work_max;

// The fixed output ceiling of the inflate kit test.
constexpr std::size_t k_output_ceiling = 65536;

// The same source shape as the kit test: the bytes not yet taken, and how many were taken.
struct span_source {
    std::span<const std::byte> data;
    std::size_t taken = 0;

    [[nodiscard]] std::span<const std::byte> peek() const noexcept { return data.subspan(taken); }
    void advance(std::size_t count) noexcept { taken += count; }
};

[[noreturn]] void broken(const char *rule) noexcept {
    std::fprintf(stderr, "inflate_fuzz: regra quebrada: %s\n", rule);
    __builtin_trap();
}

} // namespace

// libFuzzer entry point. The input is copied into a buffer of exactly `size` bytes, so a read past
// the input is a heap overflow for AddressSanitizer.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t *data, std::size_t size) {
    auto owned = std::make_unique<std::byte[]>(size);
    if (size > 0) {
        std::memcpy(owned.get(), data, size);
    }
    for (const bool zlib_wrapped : {false, true}) {
        auto state = std::make_unique<inflate_state>();
        inflate_begin(*state, zlib_wrapped, true);
        span_source source{std::span<const std::byte>(owned.get(), size)};
        std::vector<std::byte> out(k_output_ceiling);
        const inflate_result result = inflate_run(*state, source, out);
        // Four states exist. output_full is the stop at the output ceiling, not an error: a stream
        // that expands past 64 KiB ends there, and that is a verdict of its own.
        if (result.status == inflate_status::refused && state->refusal == inflate_refusal::none) {
            broken("refusal sem motivo nomeado");
        }
        if (result.written > out.size()) {
            broken("escrita acima do buffer de saida");
        }
        if (source.taken > size) {
            broken("consumo alem da entrada");
        }
        const std::uint64_t ceiling = (1 + k_inflate_table_work_max) * source.taken +
                                      result.written + k_inflate_table_work_max;
        if (inflate_work(*state) > ceiling) {
            broken("trabalho acima do teto geral (D-WP1-0061)");
        }
    }
    return 0;
}
