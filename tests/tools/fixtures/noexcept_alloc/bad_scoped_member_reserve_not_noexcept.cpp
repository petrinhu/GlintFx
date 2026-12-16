// SPDX-License-Identifier: AGPL-3.0-or-later
//
// bad_scoped_member_reserve_not_noexcept.cpp - fixture de sabotagem de
// tests/tools/check_noexcept_alloc.py (gemeo de good_scoped_member_reserve.cpp). VEREDITO ESPERADO:
// ACUSADA. O membro `first::pieces` e' um tipo do projeto cujo `reserve` NAO e' noexcept: pode
// lancar dentro de uma funcao noexcept.
#include <cstddef>

namespace {

struct throwing_list {
    bool reserve(std::size_t count);
};

struct plain_log {
    void push(int value) noexcept;
};

struct first {
    throwing_list pieces;
    bool fill(first &x, std::size_t count) noexcept;
};

struct second {
    plain_log pieces;
};

bool first::fill(first &x, std::size_t count) noexcept { return x.pieces.reserve(count); }

} // namespace
