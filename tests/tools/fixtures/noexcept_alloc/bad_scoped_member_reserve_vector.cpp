// SPDX-License-Identifier: AGPL-3.0-or-later
//
// bad_scoped_member_reserve_vector.cpp - fixture de sabotagem de
// tests/tools/check_noexcept_alloc.py (gemeo de good_scoped_member_reserve.cpp). VEREDITO ESPERADO:
// ACUSADA. O membro `first::pieces` e' std::vector: o `reserve` aloca e pode lancar, dentro de uma
// funcao noexcept.
#include <cstddef>
#include <vector>

namespace {

struct plain_log {
    void push(int value) noexcept;
};

struct first {
    std::vector<int> pieces;
    bool fill(first &x, std::size_t count) noexcept;
};

struct second {
    plain_log pieces;
};

bool first::fill(first &x, std::size_t count) noexcept {
    x.pieces.reserve(count);
    return true;
}

} // namespace
