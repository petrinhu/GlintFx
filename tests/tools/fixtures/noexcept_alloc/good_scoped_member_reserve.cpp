// SPDX-License-Identifier: AGPL-3.0-or-later
//
// good_scoped_member_reserve.cpp - fixture de sabotagem de tests/tools/check_noexcept_alloc.py
// (receptor resolvido pelo membro da classe dona da funcao, nao so' pelo nome no projeto).
// VEREDITO ESPERADO: ABSOLVIDA. `first::pieces` e' um tipo do projeto com `reserve` noexcept;
// `second::pieces` e' OUTRO tipo, sem `reserve`. O nome `pieces`, declarado com os dois tipos,
// nao pode acusar a chamada que esta dentro de `first`.
#include <cstddef>

namespace {

struct room_list {
    bool reserve(std::size_t count) noexcept;
};

struct plain_log {
    void push(int value) noexcept;
};

struct first {
    room_list pieces;
    bool fill(first &x, std::size_t count) noexcept;
};

struct second {
    plain_log pieces;
};

bool first::fill(first &x, std::size_t count) noexcept { return x.pieces.reserve(count); }

} // namespace
