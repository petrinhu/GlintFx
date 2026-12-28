// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/app_user_model_id.hpp"

#if defined(_WIN32)

#include <cstddef>
#include <new>
#include <string>

#include <objbase.h>
#include <propkey.h>
#include <propsys.h>
#include <propvarutil.h>
#include <shellapi.h>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

// app_user_model_id.cpp - see app_user_model_id.hpp's own header
// comment for scope, mechanism (SHGetPropertyStoreForWindow/PKEY_
// AppUserModel_ID/InitPropVariantFromString, each cited there with its
// own learn.microsoft.com page), and the two declared limitations
// (never run on a Windows machine; property removal on close() left
// open). The four libraries this atom needs - user32 (already linked
// by the rest of win32/), shell32 (SHGetPropertyStoreForWindow),
// ole32 (CoInitializeEx/CoUninitialize/PropVariantClear) and propsys
// (InitPropVariantFromString, and PKEY_AppUserModel_ID's own storage -
// propkey.h declares it `extern` without INITGUID, so the symbol's
// definition comes from Propsys.lib, not from this translation unit) -
// are exactly the four docs/plano-w6a-janela.md fatia 9's own row
// names ("Linka user32, shell32, ole32, propsys").
//
// HEADER CORRECTION (04909/CI run 33999687145, GODS_LAWS.md L-22):
// SHGetPropertyStoreForWindow's own page names its header as
// shellapi.h, not shobjidl.h (learn.microsoft.com/windows/win32/api/
// shellapi/nf-shellapi-shgetpropertystoreforwindow) - the original
// fatia included the wrong header for the right library, and this
// atom's own five real Windows CI jobs (never compiled locally, no
// Microsoft toolchain on this machine - the same declared limitation
// app_user_model_id.hpp's own header comment already names) caught it
// on first compile with C2039/C3861. propsys.h is added alongside it
// because IPropertyStore itself (learn.microsoft.com/windows/win32/
// api/propsys/nn-propsys-ipropertystore) is declared there, not in
// shellapi.h - shobjidl.h used to pull it in transitively, so removing
// shobjidl.h needs this explicit include to keep IPropertyStore's own
// type visible to store->SetValue()/store->Release() below. The other
// three functions this file calls (InitPropVariantFromString via
// propvarutil.h, CoInitializeEx/CoUninitialize/PropVariantClear via
// objbase.h - the combaseapi.h page for each of the three says
// "include Objbase.h") were checked against the same documentation and
// were already correct; only this one symbol was in the wrong header.

namespace glintfx::platform {

namespace {

// window_desc_validation.hpp's own validate_window_text_field() has
// already proved `value` is well-formed UTF-8 before win32_window_
// adapter::open() ever calls this function - MB_ERR_INVALID_CHARS
// stays on anyway (refuse rather than silently substitute a decode
// failure, the same Win32-side half of D-W6a-23's own divergence this
// project's window_desc_validation.hpp exists to close on the OTHER
// side).
[[nodiscard]] bool widen_utf8(std::string_view value, std::wstring &out) noexcept {
    if (value.empty()) {
        out.clear();
        return true;
    }
    const int needed = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                                             static_cast<int>(value.size()), nullptr, 0);
    if (needed <= 0) {
        return false;
    }
    // resize() CAN throw std::bad_alloc despite this function's own
    // noexcept - `out` is caller-supplied and unbounded by anything
    // this function controls, the same "not realistically
    // engineered-around, but must not reach the caller as a crash"
    // shape global_catalog.cpp's own insert() already handles for an
    // unrelated std::vector allocation, and the same reasoning core/
    // err.cpp's own with_path()/with_rejected_value() already document:
    // letting this escape a noexcept function calls std::terminate(),
    // exactly the process-abort GODS_LAWS.md GL-22 and this project's
    // "a lib NUNCA aborta o processo do consumidor" rule forbid.
    // Caught here and reported through the existing bool contract -
    // the caller already treats `false` as "could not widen", the
    // identical outcome a real encoding failure two lines below
    // produces.
    try {
        out.resize(static_cast<std::size_t>(needed));
    } catch (const std::bad_alloc &) {
        return false;
    }
    const int written = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                                              static_cast<int>(value.size()), out.data(), needed);
    return written == needed;
}

} // namespace

gltfx_rslt<void> set_window_application_id(HWND window, std::string_view application_id) noexcept {
    std::wstring wide_id;
    if (!widen_utf8(application_id, wide_id)) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("application_id"));
    }

    // CoInitializeEx tolerating RPC_E_CHANGED_MODE (app_user_model_id.
    // hpp's own "COM" paragraph): S_OK/S_FALSE means THIS call added a
    // reference (and therefore owns the matching CoUninitialize()
    // below); RPC_E_CHANGED_MODE means some other code on this thread
    // already initialized COM in a different concurrency model - still
    // usable, just not ours to tear down.
    const HRESULT com_hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool com_owned = (com_hr == S_OK || com_hr == S_FALSE);
    const bool com_usable = SUCCEEDED(com_hr) || com_hr == RPC_E_CHANGED_MODE;
    if (!com_usable) {
        // os_error_code() carries a raw platform diagnostic number
        // (core/err.hpp's own convention); an HRESULT fits the same
        // int64_t slot GetLastError() uses elsewhere in this project,
        // never interpreted by glintfx itself either way.
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::platform_failure).with_os_error_code(com_hr));
    }

    IPropertyStore *store = nullptr;
    const HRESULT store_hr = ::SHGetPropertyStoreForWindow(window, IID_PPV_ARGS(&store));
    if (FAILED(store_hr) || store == nullptr) {
        if (com_owned) {
            ::CoUninitialize();
        }
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::platform_failure).with_os_error_code(store_hr));
    }

    PROPVARIANT value{};
    const HRESULT init_hr = ::InitPropVariantFromString(wide_id.c_str(), &value);
    if (FAILED(init_hr)) {
        store->Release();
        if (com_owned) {
            ::CoUninitialize();
        }
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::platform_failure).with_os_error_code(init_hr));
    }

    // SHGetPropertyStoreForWindow's own documented Remarks (app_user_
    // model_id.hpp's own "MECHANISM" paragraph): SetValue() stores the
    // property immediately - no Commit() call needed or made here.
    const HRESULT set_hr = store->SetValue(PKEY_AppUserModel_ID, value);
    ::PropVariantClear(&value);
    store->Release();
    if (com_owned) {
        ::CoUninitialize();
    }

    if (FAILED(set_hr)) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::platform_failure).with_os_error_code(set_hr));
    }
    return gltfx_rslt<void>::ok();
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
