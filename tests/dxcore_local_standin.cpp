// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

// dxcore_local_standin.cpp - DXCORE-LOAD-SYSTEM32: a local library that carries the name of the
// system's dxcore.dll, built into the folder of dxcore_system_load_test and nowhere else. It
// exports nothing. Loading it creates the file named by GLINTFX_TEST_LOAD_MARKER, which is how the
// test tells whether this copy was the one loaded.

#include <windows.h>

extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) {
        return TRUE;
    }
    wchar_t marker_path[MAX_PATH]{};
    const DWORD length =
        ::GetEnvironmentVariableW(L"GLINTFX_TEST_LOAD_MARKER", marker_path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        return TRUE;
    }
    const HANDLE marker = ::CreateFileW(marker_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (marker != INVALID_HANDLE_VALUE) {
        ::CloseHandle(marker);
    }
    return TRUE;
}
