// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/linux_argument_file_test.cpp - APP-MAIN (arguments), Linux only: the reader of the system's
// argument block refuses a path that cannot be read, with platform_failure, and never gives a
// guessed (empty) list in its place. The reader itself is platform/wayland/system_arguments.cpp;
// this test calls it with a path that does not exist, the one refusal that needs no special file.

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "platform/wayland/system_arguments_file.hpp"

// A path that cannot be opened: the reader refuses it, and the error is platform_failure.
GLINTFX_TEST(unreadable_argument_file_is_refused_as_platform_failure) {
    const auto list = glintfx::platform::read_argument_file("/glintfx-no-such-file/cmdline");
    GLINTFX_CHECK(list.has_error());
    GLINTFX_CHECK(list.has_error() &&
                  list.err().code() == glintfx::gltfx_err_code::platform_failure);
}
