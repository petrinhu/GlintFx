// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

// platform/input/input_target_table.hpp - atom 11 of INPUT-SEQUENCE-CORE: which window receives the
// input of a surface. The surface is an opaque identifier that the adapter supplies; the adapter
// finds the window, and only then the fact enters that window's book.
// A fixed table of 64 surfaces: a window has a handful. A 65th surface is refused, declared here,
// and gets no target; bind() has no way to report it, since its signature is void noexcept.

namespace glintfx {

class input_target_table {
  public:
    void bind(std::uintptr_t surface, std::uint32_t window) noexcept;
    void unbind(std::uintptr_t surface) noexcept;
    [[nodiscard]] std::optional<std::uint32_t> target_of(std::uintptr_t surface) const noexcept;

  private:
    struct entry {
        std::uintptr_t surface = 0;
        std::uint32_t window = 0;
        bool used = false;
    };

    static constexpr std::size_t kCapacity = 64;
    [[nodiscard]] entry *find(std::uintptr_t surface) noexcept;
    [[nodiscard]] const entry *find(std::uintptr_t surface) const noexcept;

    entry m_entries[kCapacity]{};
};

} // namespace glintfx
