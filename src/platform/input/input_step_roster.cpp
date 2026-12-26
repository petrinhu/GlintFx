// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/input_step_roster.hpp"

namespace glintfx {

void input_step_roster::join(input_step_member &member) noexcept {
    member.id = m_next_id;
    m_next_id += 1;
    member.previous = nullptr;
    member.next = m_head;
    if (m_head != nullptr) {
        m_head->previous = &member;
    }
    m_head = &member;
}

void input_step_roster::leave(input_step_member &member) noexcept {
    if (member.previous != nullptr) {
        member.previous->next = member.next;
    } else if (m_head == &member) {
        m_head = member.next;
    } else {
        return; // not in this roster: nothing to unlink
    }
    if (member.next != nullptr) {
        member.next->previous = member.previous;
    }
    member.next = nullptr;
    member.previous = nullptr;
}

void input_step_roster::close_each_without_loop(input_step_member *skip,
                                                gltfx_time_point now) noexcept {
    // The next link is read before the call: close() may leave its own member, and leave()
    // clears that member's links, so reading them after the call would stop the walk early.
    const input_step_member *node = m_head;
    while (node != nullptr) {
        const input_step_member *following = node->next;
        if (node != skip && node->open_loops == 0) {
            node->close(node->context, now);
        }
        node = following;
    }
}

void input_step_roster::close_after_step_of(input_step_member &own, gltfx_time_point now) noexcept {
    own.close(own.context, now);
    close_each_without_loop(&own, now);
}

void input_step_roster::close_after_pump(gltfx_time_point now) noexcept {
    close_each_without_loop(nullptr, now);
}

void input_step_roster::for_each(void (*visit)(void *context, input_step_member &member) noexcept,
                                 void *context) noexcept {
    input_step_member *node = m_head;
    while (node != nullptr) {
        input_step_member *following = node->next;
        visit(context, *node);
        node = following;
    }
}

input_step_member *input_step_roster::find(std::uint32_t id) noexcept {
    for (input_step_member *node = m_head; node != nullptr; node = node->next) {
        if (node->id == id) {
            return node;
        }
    }
    return nullptr;
}

} // namespace glintfx
