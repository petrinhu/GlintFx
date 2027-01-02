// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cassert>
#include <cstddef>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>

#include <glintfx/gfss/token.hpp>

// gfss/token_list.hpp - the
// owned, read-only list of tokens that gltfx_gfss_tokenize() returns, in place
// of a std::vector. The type owns ONE block of exactly as many tokens as the
// text needs, so its memory never exceeds what the tokenizer ceilings allow
// (max_bytes and max_tokens, see gltfx_gfss_tokenize), and it moves without allocating.
//
// WHY A HAND-WRITTEN MOVE: the defaulted move would zero the pointer but keep
// token_count, leaving a moved-from list that reports N tokens over a null block.
// The moves below exchange both members, so a moved-from list is empty.
//
// WHY NO PUBLIC CONSTRUCTOR THAT TAKES A POINTER: the only way to build a
// non-empty list is detail::gfss_token_list_builder::adopt(), reached from
// gltfx_gfss_tokenize(). Nothing else can hand this type memory it did not
// allocate for it.
//
// LIFETIME: the tokens are views into the text the caller passed to
// gltfx_gfss_tokenize(). A list must not outlive that text, exactly the rule the
// std::string_view that each token carries already has.
//
// INVARIANT of a list returned with success: size() >= 1, and its last token
// is the <EOF-token>. An empty list is only the moved-from or default state.
//
// NO GLINTFX_API here, on purpose: the type is header-only, so its block is
// allocated and freed on the caller's side of the .so/.dll boundary. Nothing
// exported receives or returns it, so a new .so never breaks an old binary
// because of this type. One-way door: once tokenizer.hpp leaves EXPERIMENTAL,
// the layout of this class becomes a contract.

namespace glintfx::style {

static_assert(std::is_trivially_destructible_v<gltfx_gfss_token>,
              "new T[n] adds an array cookie for non-trivial T, and the exact-byte "
              "allocation test (gfss_tokenize_alloc_test.cpp) would then fail");

namespace detail {
struct gfss_token_list_builder;
} // namespace detail

class gltfx_gfss_token_list {
  public:
    gltfx_gfss_token_list() noexcept = default;
    gltfx_gfss_token_list(const gltfx_gfss_token_list &) = delete;
    gltfx_gfss_token_list &operator=(const gltfx_gfss_token_list &) = delete;

    gltfx_gfss_token_list(gltfx_gfss_token_list &&other) noexcept
        : token_block(std::move(other.token_block)),
          token_count(std::exchange(other.token_count, 0)) {}

    gltfx_gfss_token_list &operator=(gltfx_gfss_token_list &&other) noexcept {
        if (this != &other) {
            token_block = std::move(other.token_block);
            token_count = std::exchange(other.token_count, 0);
        }
        return *this;
    }

    ~gltfx_gfss_token_list() = default;

    [[nodiscard]] std::span<const gltfx_gfss_token> tokens() const noexcept {
        return {token_block.get(), token_count};
    }
    [[nodiscard]] std::size_t size() const noexcept { return token_count; }
    [[nodiscard]] bool empty() const noexcept { return token_count == 0; }
    [[nodiscard]] const gltfx_gfss_token *begin() const noexcept { return token_block.get(); }
    [[nodiscard]] const gltfx_gfss_token *end() const noexcept {
        return token_block.get() + token_count;
    }
    // Precondition: index < size(). Checked by assert in Debug, as gltfx_rslt<T>::value() is.
    [[nodiscard]] const gltfx_gfss_token &operator[](std::size_t index) const noexcept {
        assert(index < token_count &&
               "gltfx_gfss_token_list::operator[]() called with index >= size() - call size() "
               "first");
        return token_block[index];
    }

  private:
    friend struct detail::gfss_token_list_builder;
    gltfx_gfss_token_list(std::unique_ptr<gltfx_gfss_token[]> tokens, std::size_t count) noexcept
        : token_block(std::move(tokens)), token_count(count) {}

    std::unique_ptr<gltfx_gfss_token[]> token_block{};
    std::size_t token_count = 0;
};

static_assert(std::is_nothrow_move_constructible_v<gltfx_gfss_token_list>);
static_assert(std::is_nothrow_move_assignable_v<gltfx_gfss_token_list>);
static_assert(!std::is_copy_constructible_v<gltfx_gfss_token_list>);

namespace detail {
struct gfss_token_list_builder {
    [[nodiscard]] static gltfx_gfss_token_list adopt(std::unique_ptr<gltfx_gfss_token[]> tokens,
                                                     std::size_t count) noexcept {
        return gltfx_gfss_token_list(std::move(tokens), count);
    }
};
} // namespace detail

} // namespace glintfx::style
