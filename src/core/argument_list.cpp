// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/argument_list.hpp"

#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <span>
#include <utility>

namespace glintfx::core {

namespace detail {

bool block_bytes(std::size_t count, std::size_t text_bytes, std::size_t &total) noexcept {
    if (count > std::numeric_limits<std::size_t>::max() / sizeof(std::string_view)) {
        return false;
    }
    total = count * sizeof(std::string_view);
    return add_checked(total, text_bytes);
}

std::byte *reserve_block(std::size_t total) noexcept { return new (std::nothrow) std::byte[total]; }

} // namespace detail

argument_list::argument_list(std::byte *block, std::size_t count) noexcept
    : m_block(block), m_count(count) {}

argument_list::argument_list(argument_list &&other) noexcept
    : m_block(std::exchange(other.m_block, nullptr)), m_count(std::exchange(other.m_count, 0U)) {}

argument_list &argument_list::operator=(argument_list &&other) noexcept {
    if (this != &other) {
        delete[] m_block;
        m_block = std::exchange(other.m_block, nullptr);
        m_count = std::exchange(other.m_count, 0U);
    }
    return *this;
}

argument_list::~argument_list() { delete[] m_block; }

std::span<const std::string_view> argument_list::views() const noexcept {
    if (m_block == nullptr) {
        return {};
    }
    return {std::launder(reinterpret_cast<const std::string_view *>(m_block)), m_count};
}

namespace {

gltfx_rslt<argument_list> refused(gltfx_err_code code) noexcept {
    return gltfx_rslt<argument_list>::err(gltfx_err(code));
}

// The bytes of all the arguments, each followed by its zero. False when the sum would overflow.
bool raw_text_bytes(std::size_t count, const char *const *argv, std::size_t &total) noexcept {
    total = 0;
    for (std::size_t index = 0; index < count; ++index) {
        const char *const arg = argv[index] != nullptr ? argv[index] : "";
        if (!detail::add_checked(total, std::strlen(arg)) || !detail::add_checked(total, 1U)) {
            return false;
        }
    }
    return true;
}

} // namespace

gltfx_rslt<argument_list> argument_list_from_raw(int argc, const char *const *argv) noexcept {
    if (argc <= 1 || argv == nullptr) {
        return gltfx_rslt<argument_list>::ok(argument_list{});
    }
    const auto count = static_cast<std::size_t>(argc - 1);
    ++argv; // argv[0] is the program name, which the list never carries.

    // First pass: the text bytes, each argument with the zero that closes it.
    std::size_t text_bytes = 0;
    if (!raw_text_bytes(count, argv, text_bytes)) {
        return refused(gltfx_err_code::out_of_memory);
    }

    std::size_t total = 0;
    if (!detail::block_bytes(count, text_bytes, total)) {
        return refused(gltfx_err_code::out_of_memory);
    }
    std::byte *const block = detail::reserve_block(total);
    if (block == nullptr) {
        return refused(gltfx_err_code::out_of_memory);
    }
    // From here on the list owns the block, so every path out frees it.
    argument_list owned(block, count);

    // Second pass: copy each argument, then the zero, and point a view at the copy.
    auto *const views = reinterpret_cast<std::string_view *>(block);
    // The text is the tail of the block, exactly text_bytes long.
    std::span<char> text{reinterpret_cast<char *>(block + count * sizeof(std::string_view)),
                         text_bytes};
    for (std::size_t index = 0; index < count; ++index) {
        const char *const arg = argv[index] != nullptr ? argv[index] : "";
        const std::size_t length = std::strlen(arg);
        char *const start = text.data();
        std::memcpy(start, arg, length);
        start[length] = '\0';
        std::construct_at(views + index, static_cast<const char *>(start), length);
        text = text.subspan(length + 1);
    }
    return gltfx_rslt<argument_list>::ok(std::move(owned));
}

namespace {

// Index of the first zero byte at or after from, or the block size when there is none.
std::size_t nul_end(std::span<const std::byte> block, std::size_t from) noexcept {
    for (std::size_t index = from; index < block.size(); ++index) {
        if (block[index] == std::byte{0}) {
            return index;
        }
    }
    return block.size();
}

// Where the first argument starts: after the program name's NUL. A block with no NUL has no
// argument at all, so the position is the block size.
std::size_t first_argument_position(std::span<const std::byte> block) noexcept {
    const std::size_t program_end = nul_end(block, 0);
    return program_end == block.size() ? block.size() : program_end + 1U;
}

// How many arguments follow the program name, and the text bytes they need with a zero each.
bool nul_block_sizes(std::span<const std::byte> block, std::size_t &count,
                     std::size_t &text_bytes) noexcept {
    count = 0;
    text_bytes = 0;
    std::size_t position = first_argument_position(block);
    while (position < block.size()) {
        const std::size_t end = nul_end(block, position);
        if (!detail::add_checked(count, 1U) ||
            !detail::add_checked(text_bytes, end - position + 1U)) {
            return false;
        }
        position = end + 1U;
    }
    return true;
}

// Copies one argument's bytes and its closing zero to cursor, then points views[index] at them.
void copy_nul_argument(std::span<const std::byte> block, std::size_t position, std::size_t end,
                       char *cursor, std::string_view *view) noexcept {
    const std::size_t length = end - position;
    for (std::size_t offset = 0; offset < length; ++offset) {
        cursor[offset] = static_cast<char>(block[position + offset]);
    }
    cursor[length] = '\0';
    std::construct_at(view, static_cast<const char *>(cursor), length);
}

// Fills the views and the text of a block already reserved for count arguments.
void fill_nul_arguments(std::span<const std::byte> block, std::byte *storage,
                        std::size_t count) noexcept {
    auto *views = reinterpret_cast<std::string_view *>(storage);
    char *cursor = reinterpret_cast<char *>(storage + count * sizeof(std::string_view));
    std::size_t position = first_argument_position(block);
    for (std::size_t index = 0; index < count; ++index) {
        const std::size_t end = nul_end(block, position);
        copy_nul_argument(block, position, end, cursor, views + index);
        cursor += end - position + 1U;
        position = end + 1U;
    }
}

} // namespace

gltfx_rslt<argument_list>
argument_list_from_nul_separated(std::span<const std::byte> block) noexcept {
    std::size_t count = 0;
    std::size_t text_bytes = 0;
    if (!nul_block_sizes(block, count, text_bytes)) {
        return refused(gltfx_err_code::out_of_memory);
    }
    std::size_t total = 0;
    if (!detail::block_bytes(count, text_bytes, total)) {
        return refused(gltfx_err_code::out_of_memory);
    }
    std::byte *const storage = detail::reserve_block(total);
    if (storage == nullptr) {
        return refused(gltfx_err_code::out_of_memory);
    }
    // From here on the list owns the block, so every path out frees it.
    argument_list owned(storage, count);
    fill_nul_arguments(block, storage, count);
    return gltfx_rslt<argument_list>::ok(std::move(owned));
}

} // namespace glintfx::core
