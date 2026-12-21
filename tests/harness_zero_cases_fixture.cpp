// SPDX-License-Identifier: AGPL-3.0-or-later
// harness_zero_cases_fixture.cpp - deliberately registers NO case.
//
// HARNESS-ZERO-CASOS (GODS_LAWS.md GL-40, CTO finding of 30/09/2026): a test
// executable whose only case vanished (a wrong #if, a dropped GLINTFX_TEST)
// used to exit 0, so the suite stayed green with nothing proven. This file is
// the executable that must REPROVE: the harness's own main() has to refuse to
// run an empty registry. It is registered in tests/CMakeLists.txt, and
// tests/tools/harness_zero_cases_reproves.cmake requires rc == 1 and the
// refusal line (not WILL_FAIL: it accepts any failure).
//
// Do not add a GLINTFX_TEST here: the zero-case state is the whole point.

#include "harness/test_registry.hpp"
