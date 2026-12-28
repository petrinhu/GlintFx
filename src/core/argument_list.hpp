// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <limits>
#include <span>
#include <string_view>

#include <glintfx/core/err.hpp>

// core/argument_list.hpp - the program's arguments, owned by one block of memory.
//
// Why one block and not std::vector<std::string>: in the Microsoft debug heap the default
// constructors of std::vector and std::string allocate inside a noexcept function, and a refused
// allocation there ends the process (ESCOPO.md Decisao 13; the family A gate of
// tests/tools/check_noexcept_alloc.py). One block reserved with new (std::nothrow) has no STL
// member, so a refusal is a value (out_of_memory) and nothing escapes.
//
// Layout of the block: first one std::string_view per argument, then the text of every argument,
// each followed by a zero byte. The views stay valid while the list lives.
//
// Pure: no system call. The Windows adapter only reads the system command line and hands it over.

namespace glintfx::core {

// Where the UTF-16 arguments come from, without a container: at(context, index) returns argument
// number index, valid for as long as argument_list_from_utf16() runs.
struct utf16_argument_source {
    const void *context;
    std::u16string_view (*at)(const void *context, std::size_t index) noexcept;
};

class argument_list {
  public:
    argument_list() noexcept = default;
    argument_list(argument_list &&other) noexcept;
    argument_list &operator=(argument_list &&other) noexcept;
    argument_list(const argument_list &) = delete;
    argument_list &operator=(const argument_list &) = delete;
    ~argument_list();

    // Valid while this list lives. Each element is followed in memory by a zero byte.
    [[nodiscard]] std::span<const std::string_view> views() const noexcept;

  private:
    friend gltfx_rslt<argument_list> argument_list_from_raw(int argc,
                                                            const char *const *argv) noexcept;
    friend gltfx_rslt<argument_list>
    argument_list_from_utf16(std::size_t count, utf16_argument_source source) noexcept;
    friend gltfx_rslt<argument_list>
    argument_list_from_nul_separated(std::span<const std::byte> block) noexcept;

    // Takes ownership of a block laid out as above. Only the two factories call it.
    argument_list(std::byte *block, std::size_t count) noexcept;

    std::byte *m_block = nullptr;
    std::size_t m_count = 0;
};

// Copies argv[1 .. argc) as the shell gave it: the program name at argv[0] is not in the list. argc
// <= 1 or a null argv gives an empty list. A null element counts as the empty argument.
gltfx_rslt<argument_list> argument_list_from_raw(int argc, const char *const *argv) noexcept;

// Reads a block of NUL-separated bytes, the form /proc/self/cmdline has. The first element is the
// program name and is dropped; each NUL ends one argument, and a last argument with no NUL is kept.
// An empty block, or one with no NUL, gives an empty list. The bytes are copied as they are.
gltfx_rslt<argument_list>
argument_list_from_nul_separated(std::span<const std::byte> block) noexcept;

namespace detail {

// Adds amount to total. Returns false, and leaves total as it was, when the sum would not fit.
[[nodiscard]] inline bool add_checked(std::size_t &total, std::size_t amount) noexcept {
    if (amount > std::numeric_limits<std::size_t>::max() - total) {
        return false;
    }
    total += amount;
    return true;
}

// Byte size of a block with count views followed by text_bytes of text. False when it overflows.
[[nodiscard]] bool block_bytes(std::size_t count, std::size_t text_bytes,
                               std::size_t &total) noexcept;

// Reserves total bytes with new (std::nothrow). Null when the heap refuses.
[[nodiscard]] std::byte *reserve_block(std::size_t total) noexcept;

} // namespace detail

} // namespace glintfx::core
