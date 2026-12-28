// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

// platform/input/input_target_table.hpp - atom 11 of INPUT-SEQUENCE-CORE: which window receives the
// input of a surface. The surface is an opaque identifier the adapter supplies; the adapter finds
// the window. The table grows on demand; bind() answers false only when memory is refused, and then
// the table keeps what it had.

namespace glintfx {

class input_target_table {
  public:
    using reserve_probe = bool (*)(void *context, std::size_t wanted) noexcept;

    input_target_table() noexcept = default;
    explicit input_target_table(reserve_probe probe, void *context) noexcept;

    [[nodiscard]] bool bind(std::uintptr_t surface, std::uint32_t window) noexcept;
    void unbind(std::uintptr_t surface) noexcept;
    [[nodiscard]] std::optional<std::uint32_t> target_of(std::uintptr_t surface) const noexcept;

  private:
    struct entry {
        std::uintptr_t surface = 0;
        std::uint32_t window = 0;
        bool used = false;
    };

    [[nodiscard]] bool grow() noexcept;
    [[nodiscard]] bool place_in_free_entry(std::uintptr_t surface, std::uint32_t window) noexcept;
    [[nodiscard]] entry *find(std::uintptr_t surface) noexcept;
    [[nodiscard]] const entry *find(std::uintptr_t surface) const noexcept;

    reserve_probe m_probe = nullptr;
    void *m_context = nullptr;
    std::size_t m_capacity = 0;
    std::unique_ptr<entry[]> m_entries;
};

} // namespace glintfx
