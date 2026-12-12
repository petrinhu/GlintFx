// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fake_input_injector.hpp"

#include <wayland-client.h>

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>

#include "fake-input-client-protocol.h"
#include "injection_guard.hpp"

// fake_input_injector.cpp - see the header. The listeners below are the registry and
// output callbacks libwayland calls from its C dispatch, so they never throw (GL-22).

namespace glintfx::container {

namespace {

constexpr std::string_view k_app_id = "glintfx-test";
constexpr std::string_view k_reason = "glintfx container test injection";
constexpr std::uint32_t k_fake_input_max_version = 6;
constexpr std::uint32_t k_output_max_version = 2;

} // namespace

struct injector_listeners {
    static void on_global(void *data, wl_registry *registry, std::uint32_t name,
                          const char *interface, std::uint32_t version) noexcept;
    static void on_global_remove(void *, wl_registry *, std::uint32_t) noexcept {}
    static void on_mode(void *data, wl_output *, std::uint32_t flags, std::int32_t width,
                        std::int32_t height, std::int32_t) noexcept;
    static void on_geometry(void *, wl_output *, std::int32_t, std::int32_t, std::int32_t,
                            std::int32_t, std::int32_t, const char *, const char *,
                            std::int32_t) noexcept {}
    static void on_done(void *, wl_output *) noexcept {}
    static void on_scale(void *, wl_output *, std::int32_t) noexcept {}
};

namespace {

const wl_registry_listener k_registry_listener{
    .global = &injector_listeners::on_global,
    .global_remove = &injector_listeners::on_global_remove,
};

const wl_output_listener k_output_listener{
    .geometry = &injector_listeners::on_geometry,
    .mode = &injector_listeners::on_mode,
    .done = &injector_listeners::on_done,
    .scale = &injector_listeners::on_scale,
    // name and description arrive only from wl_output version 4; this injector binds 2.
    .name = nullptr,
    .description = nullptr,
};

} // namespace

void injector_listeners::on_global(void *data, wl_registry *registry, std::uint32_t name,
                                   const char *interface, std::uint32_t version) noexcept {
    auto *self = static_cast<fake_input_injector *>(data);
    if (std::strcmp(interface, org_kde_kwin_fake_input_interface.name) == 0 &&
        self->m_fake == nullptr) {
        self->m_fake_version = version;
        const std::uint32_t bound =
            version < k_fake_input_max_version ? version : k_fake_input_max_version;
        self->m_fake = static_cast<org_kde_kwin_fake_input *>(
            wl_registry_bind(registry, name, &org_kde_kwin_fake_input_interface, bound));
    } else if (std::strcmp(interface, wl_output_interface.name) == 0 && self->m_output == nullptr) {
        const std::uint32_t bound = version < k_output_max_version ? version : k_output_max_version;
        self->m_output =
            static_cast<wl_output *>(wl_registry_bind(registry, name, &wl_output_interface, bound));
        wl_output_add_listener(self->m_output, &k_output_listener, self);
    }
}

void injector_listeners::on_mode(void *data, wl_output *, std::uint32_t flags, std::int32_t width,
                                 std::int32_t height, std::int32_t) noexcept {
    auto *self = static_cast<fake_input_injector *>(data);
    if ((flags & WL_OUTPUT_MODE_CURRENT) != 0) {
        self->m_width = width;
        self->m_height = height;
        self->m_mode_seen = true;
    }
}

fake_input_injector::~fake_input_injector() { disconnect(); }

bool test_container_facts_ok(std::string &refusal) {
    const char *runtime = std::getenv("XDG_RUNTIME_DIR");
    const char *socket = std::getenv("WAYLAND_DISPLAY");
    const std::string runtime_dir = runtime != nullptr ? runtime : "";
    const std::string socket_name = socket != nullptr ? socket : "";
    const bool marker = std::filesystem::exists(std::filesystem::path(runtime_dir) / "ready");
    const bool inherited = std::getenv("WAYLAND_SOCKET") != nullptr;
    if (inside_the_test_container(runtime_dir, socket_name, marker, inherited)) {
        return true;
    }
    refusal = inherited
                  ? "recusado: WAYLAND_SOCKET definido; a conexão iria a outro lugar"
                  : "recusado: fora do container de teste (diretório, soquete ou marca ready)";
    return false;
}

bool fake_input_injector::connect() {
    if (!test_container_facts_ok(m_refusal)) {
        return false;
    }
    const char *socket = std::getenv("WAYLAND_DISPLAY");
    return open_display(socket != nullptr ? socket : "") && bind_globals();
}

bool fake_input_injector::open_display(std::string_view socket_name) {
    m_display = wl_display_connect(std::string(socket_name).c_str());
    if (m_display == nullptr) {
        m_refusal = "recusado: sem conexão com o soquete do compositor de teste";
        return false;
    }
    return true;
}

bool fake_input_injector::bind_globals() {
    wl_registry *registry = wl_display_get_registry(m_display);
    wl_registry_add_listener(registry, &k_registry_listener, this);
    round_trip();
    round_trip();                  // the output mode arrives after its bind
    wl_registry_destroy(registry); // the globals bound above stay valid without it
    if (m_fake == nullptr) {
        m_refusal = "recusado: o compositor não oferece org_kde_kwin_fake_input";
        disconnect();
        return false;
    }
    if (!fake_input_version_is_enough(m_fake_version)) {
        m_refusal = "recusado: org_kde_kwin_fake_input na versão " +
                    std::to_string(m_fake_version) + "; precisa da 5 (key é da 4, destroy é da 5)";
        disconnect();
        return false;
    }
    if (!m_mode_seen) {
        m_refusal = "recusado: o compositor não informa o modo da saída";
        disconnect();
        return false;
    }
    org_kde_kwin_fake_input_authenticate(m_fake, std::string(k_app_id).c_str(),
                                         std::string(k_reason).c_str());
    round_trip();
    return true;
}

void fake_input_injector::round_trip() noexcept {
    if (m_display != nullptr) {
        wl_display_roundtrip(m_display);
    }
}

void fake_input_injector::key(std::uint32_t code, bool down) {
    if (m_fake == nullptr) {
        return;
    }
    org_kde_kwin_fake_input_keyboard_key(m_fake, code, down ? 1U : 0U);
    round_trip();
}

void fake_input_injector::tap(std::uint32_t code) {
    if (m_fake == nullptr) {
        return;
    }
    org_kde_kwin_fake_input_keyboard_key(m_fake, code, 1U);
    org_kde_kwin_fake_input_keyboard_key(m_fake, code, 0U);
    round_trip();
}

void fake_input_injector::move_to(double x, double y) {
    if (m_fake == nullptr) {
        return;
    }
    org_kde_kwin_fake_input_pointer_motion_absolute(m_fake, wl_fixed_from_double(x),
                                                    wl_fixed_from_double(y));
    round_trip();
}

void fake_input_injector::button(std::uint32_t code, bool down) {
    if (m_fake == nullptr) {
        return;
    }
    org_kde_kwin_fake_input_button(m_fake, code, down ? 1U : 0U);
    round_trip();
}

void fake_input_injector::wheel(std::uint32_t axis, double value) {
    if (m_fake == nullptr) {
        return;
    }
    org_kde_kwin_fake_input_axis(m_fake, axis, wl_fixed_from_double(value));
    round_trip();
}

void fake_input_injector::disconnect() {
    if (m_fake != nullptr) {
        // destroy is a request of version 5 and later only; an older proxy is released locally.
        if (fake_input_version_is_enough(m_fake_version)) {
            org_kde_kwin_fake_input_destroy(m_fake);
        } else {
            wl_proxy_destroy(reinterpret_cast<wl_proxy *>(m_fake));
        }
        m_fake = nullptr;
    }
    if (m_output != nullptr) {
        wl_output_destroy(m_output);
        m_output = nullptr;
    }
    if (m_display != nullptr) {
        wl_display_disconnect(m_display);
        m_display = nullptr;
    }
}

} // namespace glintfx::container
