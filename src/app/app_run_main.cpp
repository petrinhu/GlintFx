// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "app/app_run_main.hpp"

#include <string_view>

#include "app/app_real_ports.hpp"
#include "app/app_run.hpp"
#include "platform/error_report.hpp"
#include "platform/system_arguments.hpp"

// gltfx_run_main: the real ports over the engine. The Windows console and stderr facts are not read
// yet: box_facts answers a fixed shared console and redirected stderr, so the error box is never
// asked for on any system in this version. A null argv makes the framework read the arguments the
// system gave the process (the command line on Windows, /proc/self/cmdline on Linux); a non-null
// argv is copied as it came. The Windows command line is read here, not from argc: the entry passes
// argv == nullptr, see run_main.hpp and tests/app_main_arguments_child.cpp.

namespace glintfx::app {
namespace {

class real_main_ports {
  public:
    gltfx_rslt<core::argument_list> read_arguments(int argc, const char *const *argv) noexcept {
        return core::argument_list_from_raw(argc, argv);
    }
    gltfx_rslt<core::argument_list> read_system_arguments() noexcept {
        return platform::system_arguments();
    }
    void write_stderr(std::string_view text) noexcept {
        // The platform writes the bytes: UTF-16 to a console on Windows, raw elsewhere (DC-1,
        // DC-2).
        platform::write_error_text(text);
    }
    void show_box(std::string_view) noexcept {}
    error_box_facts box_facts(bool show) const noexcept {
#ifdef _WIN32
        const host_system system = host_system::windows;
#else
        const host_system system = host_system::other;
#endif
        return error_box_facts{system, console_state::shared, stderr_target::redirected, show};
    }
    gltfx_rslt<int> run_engine(const gltfx_app_setup &setup) noexcept {
        real_ports ports{};
        return app_run_engine(ports, setup.desc, setup.callbacks, &m_failed_step);
    }
    std::string_view failed_step() const noexcept {
        return m_failed_step.empty() ? std::string_view{"run"} : m_failed_step;
    }

  private:
    std::string_view m_failed_step{};
};

} // namespace
} // namespace glintfx::app

namespace glintfx {

int gltfx_run_main(int argc, const char *const *argv,
                   gltfx_app_setup (*make_app)(gltfx_command_line) noexcept) noexcept {
    app::real_main_ports ports{};
    return app::run_main_with(ports, argc, argv, make_app);
}

} // namespace glintfx
