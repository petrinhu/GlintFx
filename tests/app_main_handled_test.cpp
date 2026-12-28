// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/app_main_handled_test.cpp - APP-MAIN 2, criterion 11a (os-app-main-2.md, section 3).
//
// With GLINTFX_MAIN_HANDLED defined before the include, main.hpp must NOT define main or WinMain:
// the program defines its own entry, and the two must link together. This program is built without
// the test harness, because the harness defines main.
//
// On Windows this program defines WinMain too. Without that, a main.hpp that wrongly defined
// WinMain under GLINTFX_MAIN_HANDLED would still link: the program would have only the one entry it
// defines itself, and the duplicate would go unseen. With WinMain defined here, the duplicate makes
// the linker refuse. The types are declared by hand, as main.hpp does, so no system header is
// included.
//
// RED, SEEN: before the entry block of main.hpp exists it has nothing to guard, so this program
// links and runs on its own. Its red can only be seen once the entry block exists WITHOUT the #if
// guard, when the linker reports a duplicate main (and, on Windows, a duplicate WinMain); that step
// belongs to the next commit.

#define GLINTFX_MAIN_HANDLED
#include <glintfx/app/main.hpp>

int main(int, char **) { return 0; }

#if defined(_WIN32)
// NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) reason: SDK tag
struct HINSTANCE__;
extern "C" int __stdcall WinMain(HINSTANCE__ *, HINSTANCE__ *, char *, int) { return 0; }
#endif
