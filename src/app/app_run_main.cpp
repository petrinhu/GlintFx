// SPDX-License-Identifier: AGPL-3.0-or-later

#include "app/app_run_main.hpp"

#include <cstdio>
#include <string_view>

#include "app/app_real_ports.hpp"
#include "app/app_run.hpp"

// gltfx_run_main: the real ports over the engine. The Windows console and stderr facts are not read
// yet: box_facts answers a fixed shared console and redirected stderr, so the error box is never
// asked for on any system in this version. The Windows command line is not read yet either: the
// entry passes argc 0, so the argument list is empty there.

namespace glintfx::app {
namespace {

class real_main_ports {
  public:
    gltfx_rslt<core::argument_list> read_arguments(int argc, const char *const *argv) noexcept {
        return core::argument_list_from_raw(argc, argv);
    }
    void write_stderr(std::string_view text) noexcept {
        // A failed write to stderr leaves no channel to report it on: the exit code still says it.
        static_cast<void>(std::fwrite(text.data(), 1, text.size(), stderr));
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
