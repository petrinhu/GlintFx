// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <string>
#include <thread>
#include <vector>

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_decode_concurrent_test.cpp - IMG-PNG, concurrent reads and decodes agree (P-76). The decode
// keeps no state between calls and no shared memory: each thread decodes every record with its own
// buffers, and each answer must match the kit exactly as the sequential run does. The invariant: a
// call owns only the memory the caller passed it.

namespace {

using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_check_record;

} // namespace

GLINTFX_TEST(concurrent_reads_and_decodes_agree) {
    constexpr std::size_t kThreads = 4;
    std::vector<std::vector<std::string>> failures(kThreads);
    std::vector<std::jthread> workers;
    workers.reserve(kThreads);
    for (std::size_t t = 0; t < kThreads; ++t) {
        workers.emplace_back([t, &failures] {
            for (const auto *record : decode_kit_all()) {
                const std::string mismatch = kit_check_record(*record);
                if (!mismatch.empty()) {
                    failures[t].push_back(mismatch);
                }
            }
        });
    }
    workers.clear();
    for (const auto &thread_failures : failures) {
        GLINTFX_CHECK(thread_failures.empty());
    }
}
