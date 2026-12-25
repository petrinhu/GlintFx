// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "platform/win32/command_line_argv.hpp"

// win32_command_line_refusal_test.cpp - APP-MAIN (arguments), the Windows half of the refusal
// contract. Its Linux twin is linux_argument_file_test: there, an unreadable argument source is a
// platform_failure; here, a refused CommandLineToArgvW (a null block) is a platform_failure. The
// mechanism differs (a file open against a system call), the observable refusal is the same, and
// GL-04 requires both sides to prove it. The seam command_line_argv_from_block() takes the block
// so the refusal can be forced without a broken system. Built only on Windows
// (tests/CMakeLists.txt).

GLINTFX_TEST(null_system_block_is_refused_as_platform_failure) {
    const auto list = glintfx::platform::command_line_argv_from_block(nullptr, 0);
    GLINTFX_CHECK(list.has_error());
    GLINTFX_CHECK(list.has_error() &&
                  list.err().code() == glintfx::gltfx_err_code::platform_failure);
}
