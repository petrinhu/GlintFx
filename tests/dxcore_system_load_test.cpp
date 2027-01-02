// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

// dxcore_system_load_test.cpp - DXCORE-LOAD-SYSTEM32: enumerate_dxcore_adapters() takes
// dxcore.dll from the Windows system directory. This executable lives in a folder of its own, next
// to a local library of the same name (dxcore_local_standin.cpp), which must stay unloaded. It
// does not link the shared library, whose own system dependencies load modules before the case.
//
// The instrument is calibrated inside the same run: the local library is there before the call, and
// loading it by its full path afterwards does create the marker file.

#include <cstdio>
#include <string>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "platform/win32/dxcore_adapter_enumeration.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace {

constexpr const wchar_t *k_library_name = L"dxcore.dll";
constexpr const wchar_t *k_marker_variable = L"GLINTFX_TEST_LOAD_MARKER";

[[nodiscard]] std::wstring module_path(HMODULE module) {
    wchar_t path[MAX_PATH]{};
    const DWORD length = ::GetModuleFileNameW(module, path, MAX_PATH);
    return length < MAX_PATH ? std::wstring(path, length) : std::wstring();
}

[[nodiscard]] std::wstring directory_of(const std::wstring &path) {
    return path.substr(0, path.find_last_of(L'\\'));
}

[[nodiscard]] std::wstring system_directory() {
    wchar_t path[MAX_PATH]{};
    const UINT length = ::GetSystemDirectoryW(path, MAX_PATH);
    return length < MAX_PATH ? std::wstring(path, length) : std::wstring();
}

[[nodiscard]] bool same_text_ignoring_case(const wchar_t *left, const wchar_t *right) {
    return ::CompareStringOrdinal(left, -1, right, -1, TRUE) == CSTR_EQUAL;
}

[[nodiscard]] bool file_exists(const std::wstring &path) {
    return ::GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

struct known_dll_list {
    DWORD entries = 0;
    bool names_the_library = false;
};

// A name on the system's KnownDLLs list is taken from the system whatever the load call says, and
// then this test could not tell one load call from another.
[[nodiscard]] known_dll_list read_known_dll_list() {
    known_dll_list list;
    HKEY key = nullptr;
    if (::RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                        L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\KnownDLLs", 0,
                        KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
        return list;
    }
    for (DWORD index = 0;; ++index) {
        wchar_t name[256]{};
        wchar_t data[MAX_PATH]{};
        DWORD name_length = 256;
        DWORD data_bytes = sizeof(data) - sizeof(wchar_t);
        if (::RegEnumValueW(key, index, name, &name_length, nullptr, nullptr,
                            reinterpret_cast<BYTE *>(data), &data_bytes) != ERROR_SUCCESS) {
            break;
        }
        ++list.entries;
        list.names_the_library =
            list.names_the_library || same_text_ignoring_case(data, k_library_name);
    }
    ::RegCloseKey(key);
    return list;
}

} // namespace

GLINTFX_TEST(dxcore_library_comes_from_the_system_directory) {
    const std::wstring folder = directory_of(module_path(nullptr));
    const std::wstring local_library = folder + L"\\" + k_library_name;
    const std::wstring marker = folder + L"\\dxcore_local_standin.loaded";

    const known_dll_list known = read_known_dll_list();
    std::printf("dxcore_system_load_test: KnownDLLs entries=%lu names_dxcore=%d\n", known.entries,
                known.names_the_library ? 1 : 0);
    GLINTFX_CHECK(known.entries > 0);
    GLINTFX_CHECK(!known.names_the_library);

    // A module already in the process is handed back without any search.
    const HMODULE present = ::GetModuleHandleW(k_library_name);
    std::printf("dxcore_system_load_test: present_before_the_call=%ls\n",
                present != nullptr ? module_path(present).c_str() : L"(none)");
    GLINTFX_CHECK(present == nullptr);
    GLINTFX_CHECK(file_exists(local_library));
    ::DeleteFileW(marker.c_str());
    GLINTFX_CHECK(!file_exists(marker));
    GLINTFX_CHECK(::SetEnvironmentVariableW(k_marker_variable, marker.c_str()) != 0);

    const glintfx::gltfx_rslt<std::vector<dxcore_adapter_facts>> result =
        enumerate_dxcore_adapters();
    const HMODULE loaded = ::GetModuleHandleW(k_library_name);
    const std::wstring loaded_path = loaded != nullptr ? module_path(loaded) : std::wstring();
    std::printf("dxcore_system_load_test: enumeration_ok=%d loaded_from=%ls\n",
                result.has_value() ? 1 : 0, loaded_path.c_str());

    GLINTFX_CHECK(!file_exists(marker));
    if (loaded != nullptr) {
        GLINTFX_CHECK(
            same_text_ignoring_case(directory_of(loaded_path).c_str(), system_directory().c_str()));
    }

    // Calibration: this same copy, loaded by its full path, does create the marker.
    GLINTFX_CHECK(::LoadLibraryW(local_library.c_str()) != nullptr);
    GLINTFX_CHECK(file_exists(marker));
    ::DeleteFileW(marker.c_str());
}
