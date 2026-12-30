// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// app_entry_probe.cpp - APP-API, criterion 11 of the plan: a program with a
// plain main() must start, run its static constructors, read the GlintFx
// version, return its exit code and run its static destructors when it is
// linked as a window program with no console (/SUBSYSTEM:WINDOWS,
// /ENTRY:mainCRTStartup).
//
// tests/CMakeLists.txt builds this one file twice on Windows: as a console
// program and as a window program. Nothing here opens a window. The static
// object proves its constructor ran (it sets value_) and its destructor ran
// (it writes the marker file whose path arrives in argv[1]). The exit code is
// value_ plus the minor version of the library, so a wrong constant or a wrong
// version read changes the code the checker expects.
#include <glintfx/core/version.hpp>

#include <fstream>

namespace {

constexpr int static_base = 19;

const char *marker_path = nullptr;

class static_probe {
  public:
    static_probe() noexcept : value_(static_base) {}

    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    ~static_probe() {
        if (marker_path == nullptr) {
            return;
        }
        std::ofstream marker(marker_path, std::ios::binary);
        marker << "done";
    }

    static_probe(const static_probe &) = delete;
    static_probe &operator=(const static_probe &) = delete;

    [[nodiscard]] int value() const noexcept { return value_; }

  private:
    int value_;
};

const static_probe probe_object{};

} // namespace

// NOLINTNEXTLINE(misc-const-correctness) reason: main signature
int main(int argc, char **argv) {
    if (argc < 2) {
        return 2;
    }
    marker_path = argv[1];
    const glintfx::version library = glintfx::runtime_version();
    return probe_object.value() + static_cast<int>(library.minor_version);
}
