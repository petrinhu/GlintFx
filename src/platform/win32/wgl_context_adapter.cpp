// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/wgl_context_adapter.hpp"

#if defined(_WIN32)

#include <new>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <glintfx/core/err_code.hpp>

#include "platform/gl/gfx_format_decision.hpp"
#include "platform/gl/gl_memory_facts.hpp"
#include "platform/gl/gl_version_policy.hpp"
#include "platform/gl/gpu_kind_report.hpp"
#include "platform/gl/gpu_kind_seam.hpp"
#include "platform/gl/memory_separation_kind.hpp"
#include "platform/win32/dxcore_adapter_enumeration.hpp"
#include "platform/win32/dxcore_adapter_match.hpp"
#include "platform/win32/dxcore_gpu_kind.hpp"
#include "platform/win32/gl_device_luid.hpp"
#include "platform/win32/wgl_extension_loader.hpp"
#include "platform/win32/wgl_pixel_format_cascade.hpp"
#include "platform/win32/wgl_proc_address.hpp"
#include "platform/win32/window_adapter.hpp"

// wgl_context_adapter.cpp - X-WGL (docs/plano-w6b-placa-e-laco.md
// fatia 4, D-W6b-1/4/6/7/17/18, GODS_LAWS.md GL-04/GL-07/GL-17/GL-19/GL-31):
// the real WGL calls wgl_context_adapter.hpp's own header comment
// names, one atom per named step, correspondence by correspondence
// with egl_context_adapter.cpp one directory over (this fatia's own
// team-lead briefing, 06/09/2026).
//
// GL FUNCTIONS DECLARED BY HAND, LINKED DIRECTLY AGAINST opengl32.lib
// (GODS_LAWS.md GL-07, D-W6b's own "aparato Mesa do servidor"): unlike
// the Wayland side (which resolves glGetString/glGetIntegerv through
// eglGetProcAddress because this project never links -lGL at all),
// glGetString and glGetIntegerv are GL 1.0/1.1 core functions Windows'
// own opengl32.dll exports DIRECTLY - the same fixed-address category
// tests/win32_runner_probe_test.cpp's own header comment already
// documents for glGetString, and src/platform/win32/CMakeLists.txt's
// own sibling comment for user32 already establishes as the house
// convention for a Win32 system library ("Win32 counts as system API
// for the dependency-zero rule, GODS_LAWS.md GL-07"). Declared here by
// hand rather than through a vendored <GL/gl.h> (this project
// deliberately never includes one, src/render/gl_abi.hpp's own header
// comment), sourced against the SAME vendored registry gl_abi.hpp is
// itself measured against (third_party/khronos/gl.xml: GL_RENDERER
// 0x1F01, GL_MAJOR_VERSION 0x821B, GL_MINOR_VERSION 0x821C, GL_CONTEXT_
// PROFILE_MASK 0x9126 - the SAME four constants egl_context_adapter.cpp
// already declares this same way one directory over).
//
// wglChoosePixelFormatARB/wglCreateContextAttribsARB/wglSwapIntervalEXT
// have NO fixed address (extensions, resolved only through wgl_
// extension_loader.hpp's own disposable-window dance, this fatia) -
// this is why D-W6a-18's own two-tier split (fixed vs. extension)
// matters: glGetString/glGetIntegerv below need no loader at all.
//
// WGL_ARB_pixel_format / WGL_ARB_multisample / WGL_ARB_framebuffer_sRGB
// / WGL_ARB_create_context(_profile) token values below are copied from
// their own published Khronos registry token tables (GODS_LAWS.md
// GL-29: a specification's PUBLIC token values are learned, not
// "plagiarized" - no implementation code is copied, only integer
// constants a program needs to speak the extension), the SAME
// technique tests/win32_runner_probe_test.cpp's own header comment
// already documents and cites for WGL_CONTEXT_MAJOR_VERSION_ARB and
// its siblings:
//   https://registry.khronos.org/OpenGL/extensions/ARB/WGL_ARB_pixel_format.txt
//   https://registry.khronos.org/OpenGL/extensions/ARB/WGL_ARB_multisample.txt
//   https://registry.khronos.org/OpenGL/extensions/ARB/WGL_ARB_framebuffer_sRGB.txt
//   https://registry.khronos.org/OpenGL/extensions/ARB/WGL_ARB_create_context.txt
//   https://registry.khronos.org/OpenGL/extensions/ARB/WGL_ARB_create_context_profile.txt
//   https://registry.khronos.org/OpenGL/extensions/EXT/WGL_EXT_swap_control_tear.txt

namespace glintfx::platform {

namespace {

using gl_enum = unsigned int;
using gl_ubyte = unsigned char;
using gl_int = int;

constexpr gl_enum k_gl_renderer = 0x1F01;
constexpr gl_enum k_gl_major_version = 0x821B;
constexpr gl_enum k_gl_minor_version = 0x821C;
constexpr gl_enum k_gl_context_profile_mask = 0x9126;

using gl_get_string_fn = const gl_ubyte *(WINAPI *)(gl_enum);
using gl_get_integerv_fn = void(WINAPI *)(gl_enum, gl_int *);

// The pixel format tokens (WGL_ARB_pixel_format, _multisample, _framebuffer_sRGB) live with the
// cascade, in wgl_pixel_format_cascade.cpp (D-SRGB-2, GL-17).
// WGL_ARB_create_context / WGL_ARB_create_context_profile - same
// values tests/win32_runner_probe_test.cpp already cites.
constexpr int k_wgl_context_major_version_arb = 0x2091;
constexpr int k_wgl_context_minor_version_arb = 0x2092;
constexpr int k_wgl_context_profile_mask_arb = 0x9126;

using wgl_create_context_attribs_arb_fn = HGLRC(WINAPI *)(HDC, HGLRC, const int *);
using wgl_swap_interval_ext_fn = BOOL(WINAPI *)(int);

} // namespace

// glGetString/glGetIntegerv - GL 1.0/1.1 core, exported DIRECTLY by
// opengl32.dll (this file's own header comment) - declared at
// namespace scope, outside the anonymous namespace above, the same
// "extern "C" language linkage belongs at ordinary namespace scope"
// reasoning tests/win32_runner_probe_test.cpp's own header comment
// already gives for its own identical declaration of glGetString.
extern "C" const gl_ubyte *WINAPI glGetString(gl_enum name);
extern "C" void WINAPI glGetIntegerv(gl_enum pname, gl_int *params);
extern "C" gl_enum WINAPI glGetError(void);

namespace {

// classify_current_gpu() - GL-GPU-KIND (docs/plano-w6b-fatias-5b-
// revisao.md sec. 3/4.1, D-W6b-37): the Win32 mirror of egl_context_
// adapter.cpp's own function of the same name, one directory over -
// LUID match against DXCore's own enumeration, `classify_dxcore_gpu()`
// for the matched adapter, then a call into gpu_kind_seam.hpp's own
// two pure functions (via 1 exclusion, over EVERY adapter classified
// against ITSELF; via 2, GL_NVX_gpu_memory_info) when DXCore itself
// does not resolve `IsIntegrated` (D-W6b-37 regra 4) - CONSERTO
// 07/09/2026 (revisão adversarial da fatia 5b; ver gpu_kind_seam.hpp's
// own header comment for the achado and the RED literal).
[[nodiscard]] std::pair<glintfx::gltfx_gpu_kind, std::uint32_t>
classify_current_gpu(std::string_view renderer_name, gl_get_integerv_fn get_integerv,
                     void *get_unsigned_bytev_ext) noexcept {
    using glintfx::gltfx_gpu_kind;
    using glintfx::k_gltfx_gpu_index_unknown;
    using glintfx::platform::resolve_kernel_and_exclusion;
    using glintfx::platform::resolve_memory_separation;

    const gltfx_rslt<std::vector<dxcore_adapter_facts>> adapters = enumerate_dxcore_adapters();
    if (adapters.has_error()) {
        return {gltfx_gpu_kind::unknown, k_gltfx_gpu_index_unknown};
    }
    const std::vector<dxcore_adapter_facts> &list = adapters.value();

    const std::uint64_t gl_luid =
        read_gl_device_luid(reinterpret_cast<gl_get_unsigned_bytev_ext_fn>(get_unsigned_bytev_ext));

    const std::optional<std::size_t> matched = match_dxcore_adapter(list, gl_luid, renderer_name);
    const gltfx_gpu_kind kernel_kind = classify_dxcore_gpu(list, matched);

    // O PORTÃO DE CERTEZA (CONSERTO 07/09/2026): só há certeza de que
    // NÃO é software quando o DXCore respondeu de verdade `IsHardware`
    // PARA O ADAPTADOR CASADO com este contexto - "não casou nenhum
    // adaptador" e "o DXCore não sabe responder a propriedade" são as
    // duas formas de "o sistema não disse nada" (regras 1 e 2 de
    // D-W6b-37), NUNCA "é hardware" - antes deste conserto, as duas
    // caíam na via 2 do mesmo jeito que um `IsHardware=true` real, e é
    // exatamente o achado da revisão adversarial.
    const bool definitely_not_software =
        matched.has_value() && list[*matched].hardware_supported && list[*matched].is_hardware;

    std::vector<gltfx_gpu_kind> kinds;
    if (kernel_kind == gltfx_gpu_kind::unknown && matched.has_value()) {
        // reserve()/push_back() below can both throw std::bad_alloc -
        // the SAME "no exception crosses a noexcept boundary" guard
        // dxcore_adapter_enumeration.cpp's own read_driver_description()/
        // enumerate_dxcore_adapters() already apply one file over
        // (GODS_LAWS.md GL-22; clang-tidy bugprone-exception-escape, CI
        // run 34168049144, "Windows - Lint", 07/09/2026). This function
        // has no gltfx_rslt<T> to carry a failure through (it returns a
        // plain std::pair, D-W6b-37's own shape) - degrading to the
        // SAME `{unknown, k_gltfx_gpu_index_unknown}` pair the
        // `adapters.has_error()` early return above already hands back
        // is this function's own honest default (D-W6b-13), not a
        // guess at an exclusion this list could no longer be built for.
        try {
            kinds.reserve(list.size());
            for (std::size_t i = 0; i < list.size(); ++i) {
                kinds.push_back(classify_dxcore_gpu(list, i));
            }
        } catch (const std::bad_alloc &) {
            return {gltfx_gpu_kind::unknown, k_gltfx_gpu_index_unknown};
        }
    }

    const std::uint32_t enumeration_index =
        matched.has_value() ? static_cast<std::uint32_t>(*matched) : k_gltfx_gpu_index_unknown;

    const gltfx_gpu_kind after_via1 =
        resolve_kernel_and_exclusion(kernel_kind, enumeration_index, kinds);

    // A via 2 só é LIDA (uma chamada GL de verdade) quando ainda falta
    // resposta E há certeza de que não é software - nunca lida e
    // depois descartada (gpu_kind_seam.hpp's own header comment).
    std::optional<gltfx_gpu_kind> via2;
    if (after_via1 == gltfx_gpu_kind::unknown && definitely_not_software) {
        auto get_error = reinterpret_cast<gl_get_error_fn>(&glGetError);
        auto get_integerv_shared = reinterpret_cast<::gl_get_integerv_fn>(get_integerv);
        const gl_memory_facts memory_facts = read_gl_memory_facts(get_integerv_shared, get_error);
        via2 = classify_by_memory_separation(memory_facts);
    }

    const gltfx_gpu_kind kind =
        resolve_memory_separation(after_via1, definitely_not_software, via2);

    // CORE-LOG CL-7 (TODO.md W5, GODS_LAWS.md GL-04): the one real
    // emission this project's structured-log recebedor carries -
    // WIN32 SIDE, the mirror of egl_context_adapter.cpp's own
    // classify_current_gpu() (same paragraph there, verbatim): calls
    // the SAME two functions with this side's own already-computed
    // inputs, right before this function's own equivalent return -
    // paridade by the compiler sharing one definition (gpu_kind_
    // report.cpp), never by two files read side by side.
    glintfx::platform::report_gpu_kind_resolved(glintfx::platform::resolve_gpu_kind_report(
        kernel_kind, enumeration_index, kinds, definitely_not_software, via2));

    return {kind, enumeration_index};
}

} // namespace

win32_gl_context_adapter::~win32_gl_context_adapter() { close(); }

gltfx_rslt<void> win32_gl_context_adapter::set_pixel_format_once(
    const wgl_extension_pointers &loaded,
    std::span<const gltfx_gfx_option_entry> options) noexcept {
    // D-SRGB2-2/3: the extension, the choose, the query, the neutral decision, and only then the
    // one SetPixelFormat. The order of the refusals is gfx_format_decision.hpp's, the SAME the EGL
    // adapter calls (GL-04): no option is ever opened without being honored (D-W6b-17).
    const wgl_format_request request = read_wgl_format_request(options);
    const bool srgb_advertised = loaded.advertised.framebuffer_srgb;
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast) reason: the dlsym-style cast.
    const auto choose =
        reinterpret_cast<wgl_choose_pixel_format_arb_fn>(loaded.choose_pixel_format_arb);
    const wgl_format_choice choice = choose_wgl_formats(m_dc, choose, request, srgb_advertised);

    // REOPEN (CONSERTO 07/09/2026, achado no integrador run 34173289506): the window's pixel format
    // can be set only ONCE and close() never unbinds it, so a second open() over the same window
    // reuses the bound one (::GetPixelFormat, 0 when none). D-SRGB2-2: the sRGB is confirmed on the
    // format that will STAY bound - the bound one on a reopen, the chosen one on a first open.
    const int bound_format = ::GetPixelFormat(m_dc);
    const int format_to_bind = bound_format != 0 ? bound_format : choice.format;
    m_srgb_requested = request.srgb;
    m_srgb_advertised = srgb_advertised;
    m_srgb_confirmed =
        request.srgb && choice.found &&
        confirm_wgl_srgb_capable(m_dc, loaded.get_pixel_format_attribiv_arb, format_to_bind);

    const gfx_format_facts facts =
        make_wgl_format_facts(request, choice, srgb_advertised, m_srgb_confirmed);
    if (const gltfx_rslt<void> refusal =
            wgl_refusal_result(decide_gfx_format(facts), choice.os_error);
        refusal.has_error()) {
        return refusal;
    }
    m_msaa_supported = choice.found;
    if (bound_format != 0) {
        return gltfx_rslt<void>::ok();
    }
    return bind_wgl_pixel_format(m_dc, choice.format);
}

gltfx_rslt<void>
win32_gl_context_adapter::create_context(void *create_context_attribs_arb) noexcept {
    const auto create =
        reinterpret_cast<wgl_create_context_attribs_arb_fn>(create_context_attribs_arb);

    const int context_attribs[] = {
        k_wgl_context_major_version_arb,
        3,
        k_wgl_context_minor_version_arb,
        3,
        k_wgl_context_profile_mask_arb,
        static_cast<int>(k_gl_context_core_profile_bit),
        0,
    };
    // GEMEO (GODS_LAWS.md L-17/GL-22) - ver set_pixel_format_once()'s
    // own header comment acima para o incidente completo.
    ::SetLastError(0);
    HGLRC context = create(m_dc, nullptr, context_attribs);
    if (context == nullptr) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure)
                                         .with_rejected_value("wgl_context")
                                         .with_os_error_code(::GetLastError()));
    }
    m_context = context;

    // GEMEO (GODS_LAWS.md L-17/GL-22) - mesmo motivo do comentario acima.
    ::SetLastError(0);
    if (::wglMakeCurrent(m_dc, m_context) == 0) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure)
                                         .with_rejected_value("wgl_make_current")
                                         .with_os_error_code(::GetLastError()));
    }

    gl_int major = 0;
    gl_int minor = 0;
    gl_int profile_mask = 0;
    glGetIntegerv(k_gl_major_version, &major);
    glGetIntegerv(k_gl_minor_version, &minor);
    glGetIntegerv(k_gl_context_profile_mask, &profile_mask);

    if (const gltfx_rslt<void> version_ok = validate_gl_context_version(
            static_cast<std::uint32_t>(major), static_cast<std::uint32_t>(minor),
            static_cast<std::uint32_t>(profile_mask));
        version_ok.has_error()) {
        return version_ok;
    }

    const gl_ubyte *renderer = glGetString(k_gl_renderer);
    const std::string_view renderer_name =
        renderer != nullptr ? reinterpret_cast<const char *>(renderer) : std::string_view{};

    // D-W6b-32: resolved through the SAME resolve_wgl_proc_address()
    // atom proc_address() below hands a consumer - glGetUnsignedBytevEXT
    // is a GL 3.0+ extension entry point, never a fixed opengl32.dll
    // export (unlike glGetString/glGetIntegerv above).
    void *get_unsigned_bytev_ext = resolve_wgl_proc_address("glGetUnsignedBytevEXT");
    const auto [gpu_kind, gpu_index] =
        classify_current_gpu(renderer_name, &glGetIntegerv, get_unsigned_bytev_ext);
    m_gpu.learn(gpu_kind, renderer_name, gpu_index);
    return gltfx_rslt<void>::ok();
}

gltfx_rslt<void>
win32_gl_context_adapter::open(win32_window_adapter &window,
                               std::span<const gltfx_gfx_option_entry> options) noexcept {
    if (!window.is_open()) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("window"));
    }
    HWND hwnd = window.native_handle();
    if (hwnd == nullptr) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("window"));
    }

    const gltfx_rslt<wgl_extension_pointers> loaded = load_wgl_extension_pointers();
    if (loaded.has_error()) {
        return gltfx_rslt<void>::err(loaded.err());
    }
    m_swap_interval_ext = loaded.value().swap_interval_ext;

    // GEMEO (GODS_LAWS.md L-17/GL-22) - ver set_pixel_format_once()'s
    // own header comment acima para o incidente completo.
    ::SetLastError(0);
    m_dc = ::GetDC(hwnd);
    if (m_dc == nullptr) {
        close();
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure)
                                         .with_rejected_value("device_context")
                                         .with_os_error_code(::GetLastError()));
    }
    m_window = hwnd;

    if (const gltfx_rslt<void> pixel_format_ok = set_pixel_format_once(loaded.value(), options);
        pixel_format_ok.has_error()) {
        close();
        return pixel_format_ok;
    }

    if (const gltfx_rslt<void> context_ok =
            create_context(loaded.value().create_context_attribs_arb);
        context_ok.has_error()) {
        close();
        return context_ok;
    }

    // D-W6b-18, D-SRGB2-5: a FACT the loader read, never a second search of the list here.
    m_adaptive_supported = loaded.value().advertised.swap_control_tear;

    // vsync is `live` (gfx_option.hpp), but the opening list may still
    // carry it (D-W6b-18's own default, resolved by gl_context_facade.
    // cpp's own resolve_full_option_table() into EVERY call's `options`
    // span, requested-or-default) - applying it here is what makes
    // wglSwapIntervalEXT actually get called at least once per open(),
    // the SAME "mechanism differs, effect equal" contract D-W6b-6/18
    // promise a consumer.
    for (const gltfx_gfx_option_entry &entry : options) {
        if (entry.id == gltfx_gfx_option::vsync) {
            if (const gltfx_rslt<void> vsync_ok = apply_option(entry); vsync_ok.has_error()) {
                close();
                return vsync_ok;
            }
            break;
        }
    }

    return gltfx_rslt<void>::ok();
}

void win32_gl_context_adapter::close() noexcept {
    if (m_context != nullptr) {
        if (::wglGetCurrentContext() == m_context) { // never another window's context
            ::wglMakeCurrent(nullptr, nullptr);
        }
        ::wglDeleteContext(m_context);
        m_context = nullptr;
    }
    if (m_dc != nullptr && m_window != nullptr) {
        ::ReleaseDC(m_window, m_dc);
    }
    m_dc = nullptr;
    m_window = nullptr;
    m_swap_interval_ext = nullptr;
    m_gpu = gpu_kind_state{};
    m_swap_calls_issued = 0;
    // A reopened context shows its (new) window on the first frame again.
    m_first_present_map.reset();
    m_msaa_supported = false;
    m_srgb_requested = false;
    m_srgb_advertised = false;
    m_srgb_confirmed = false;
    m_adaptive_supported = false;
}

gltfx_rslt<void> win32_gl_context_adapter::make_current() noexcept {
    // GEMEO (GODS_LAWS.md L-17/GL-22) - ver set_pixel_format_once()'s
    // own header comment acima para o incidente completo.
    ::SetLastError(0);
    if (::wglMakeCurrent(m_dc, m_context) == 0) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure)
                                         .with_rejected_value("wgl_make_current")
                                         .with_os_error_code(::GetLastError()));
    }
    return gltfx_rslt<void>::ok();
}

// swap_buffers(): why it is written this way (moved out of the body, GL-17: a comment says WHY;
// W8 deep verification C2-1, D-W8-2022). In the order of the code they explain:
//
// D-W6b-6's own Windows mechanism: present_would_skip() (IsIconic()
// under the hood) in place of the Wayland side's own frame-callback
// budget - checked UNCONDITIONALLY (never gated on the current
// vsync value, unlike Wayland where vsync=off skips the wait
// entirely): a minimized top-level window costs CPU to paint into
// for no observer on this platform regardless of v-sync, the
// busca's own finding (sec. 0, "Janela minimizada no Windows:
// SwapBuffers nao bloqueia... mas desenhar para janela minimizada
// e CPU jogado fora"). LOOP-RUN fatia 7 (D-W6b-46): this is now the
// SAME atom gltfx_loop's own oculto-wait sonda calls through the
// gl_context_adapter_port, one check instead of two.
//
// GEMEO DO GEMEO (GODS_LAWS.md GL-17/L-22, INCIDENTE-FONTE desta
// fatia, medido no integrador run 34171429194, "Windows -
// estatico"): a fatia anterior (comentario logo abaixo) ja tinha
// anexado ::GetLastError() aqui, mas NUNCA limpava o thread-local
// antes de chamar ::SwapBuffers() - a chamada real relatou
// os_error_code=203 (ERROR_ENVVAR_NOT_FOUND, "o sistema nao
// conseguiu encontrar a opcao de ambiente informada",
// learn.microsoft.com/windows/win32/debug/system-error-codes--0-
// 499-), um erro sem relacao nenhuma com apresentar um quadro -
// residuo de alguma chamada bem-sucedida anterior, nunca a causa
// real. ::SetLastError(0) IMEDIATAMENTE antes e' o idioma que a
// propria documentacao do GetLastError() recomenda (ver o header
// comment deste arquivo).
// WIN-MAP-FIRST-PRESENT (D-W8-38, D-W5-8): the first frame that is not skipped maps the window,
// BEFORE SwapBuffers, as on Wayland the first committed buffer maps the surface. A window that
// was never shown is not "hidden": only IsIconic() skips (above), so the loop reaches this
// line.
// The error is the atom's own non-zero code (never GetLastError() here: it can be 0 on a
// failure).
//
// with_os_error_code(::GetLastError()) - THE GEMEO this file
// itself was missing (GODS_LAWS.md GL-17/CLAUDE.md "ao corrigir,
// procurar o gemeo"): every OTHER win32/ adapter that returns
// platform_failure from a failed Win32 call already attaches
// ::GetLastError() this same way (display_adapter.cpp,
// window_adapter.cpp, seat_adapter.cpp, app_user_model_id.cpp)
// - this file's nine platform_failure sites, swap_buffers()
// included, were the one place in src/platform/win32/ that did
// not, leaving a caller (and this file's own iconic_present
// test) with no way to see WHY a real SwapBuffers() call
// failed on the real Windows runner, only THAT it did.
gltfx_rslt<gltfx_present_outcome> win32_gl_context_adapter::swap_buffers() noexcept {
    if (present_would_skip()) {
        return gltfx_rslt<gltfx_present_outcome>::ok(gltfx_present_outcome::skipped_hidden);
    }
    if (const DWORD map_error = m_first_present_map.map_once(m_window); map_error != 0) {
        return gltfx_rslt<gltfx_present_outcome>::err(gltfx_err(gltfx_err_code::platform_failure)
                                                          .with_rejected_value("show_window")
                                                          .with_os_error_code(map_error));
    }
    ::SetLastError(0);
    if (::SwapBuffers(m_dc) == 0) {
        return gltfx_rslt<gltfx_present_outcome>::err(gltfx_err(gltfx_err_code::platform_failure)
                                                          .with_rejected_value("swap_buffers")
                                                          .with_os_error_code(::GetLastError()));
    }
    ++m_swap_calls_issued;
    return gltfx_rslt<gltfx_present_outcome>::ok(gltfx_present_outcome::presented);
}

void *win32_gl_context_adapter::proc_address(std::string_view name) const noexcept {
    return resolve_wgl_proc_address(name);
}

gltfx_rslt<void> win32_gl_context_adapter::call_swap_interval(int interval) noexcept {
    if (m_swap_interval_ext == nullptr) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::unsupported).with_rejected_value("vsync"));
    }
    const auto swap_interval = reinterpret_cast<wgl_swap_interval_ext_fn>(m_swap_interval_ext);
    // GEMEO (GODS_LAWS.md L-17/GL-22) - ver set_pixel_format_once()'s
    // own header comment (proximo do topo deste arquivo) para o
    // incidente completo.
    ::SetLastError(0);
    if (swap_interval(interval) == 0) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure)
                                         .with_rejected_value("wgl_swap_interval")
                                         .with_os_error_code(::GetLastError()));
    }
    return gltfx_rslt<void>::ok();
}

gltfx_rslt<void> win32_gl_context_adapter::apply_option(gltfx_gfx_option_entry entry) noexcept {
    if (entry.id == gltfx_gfx_option::vsync) {
        if (entry.value == 2) { // adaptive - D-W6b-18
            if (!m_adaptive_supported) {
                return gltfx_rslt<void>::err(
                    gltfx_err(gltfx_err_code::unsupported).with_rejected_value("vsync"));
            }
            return call_swap_interval(-1);
        }
        return call_swap_interval(entry.value != 0 ? 1 : 0);
    }

    // Every other `live` id (frame_rate_cap, preset) is accepted here
    // with no effect of its own: a preset never reaches this adapter
    // (gl_context_facade.cpp expands it into its rows first), and
    // frame_rate_cap is acted on by the loop, never by this layer - see
    // this class's own header comment on apply_option().
    return gltfx_rslt<void>::ok();
}

gltfx_gfx_option_support
win32_gl_context_adapter::option_support(gltfx_gfx_option id) const noexcept {
    switch (id) {
    case gltfx_gfx_option::vsync:
        // D-W6b-16's own "nunca degrada em silencio", applied at the
        // whole-option level: a driver with no WGL_EXT_swap_control at
        // all (wgl_extension_loader.hpp's own struct comment) reports
        // unsupported_here rather than silently accepting a request it
        // can never honor.
        return m_swap_interval_ext != nullptr ? gltfx_gfx_option_support::supported
                                              : gltfx_gfx_option_support::unsupported_here;
    case gltfx_gfx_option::frame_rate_cap:
    case gltfx_gfx_option::gpu_preference:
    case gltfx_gfx_option::preset:
        return gltfx_gfx_option_support::supported;
    case gltfx_gfx_option::msaa_samples:
        return m_msaa_supported ? gltfx_gfx_option_support::supported
                                : gltfx_gfx_option_support::unsupported_here;
    case gltfx_gfx_option::srgb_framebuffer:
        // D-SRGB2-1: the SAME rule as the EGL adapter, one function in gfx_format_decision.hpp.
        return srgb_option_support(m_srgb_requested, m_srgb_advertised, m_srgb_confirmed);
    case gltfx_gfx_option::auto_choice_reason:
    case gltfx_gfx_option::power_source:
    case gltfx_gfx_option::power_saver:
    case gltfx_gfx_option::suggested_preset:
        return gltfx_gfx_option_support::read_only_here;
    }
    return gltfx_gfx_option_support::unsupported_here;
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
