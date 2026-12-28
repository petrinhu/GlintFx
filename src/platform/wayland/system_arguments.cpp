// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/system_arguments.hpp"

#include <cerrno>
#include <cstddef>
#include <fcntl.h>
#include <new>
#include <span>
#include <unistd.h>

#include "platform/wayland/system_arguments_file.hpp"

// The Linux definition of system_arguments(): the argument block the kernel keeps for this process,
// /proc/self/cmdline. Its bytes are the arguments as the shell gave them, NUL-separated, so they go
// to the list unchanged (command_line.hpp, "on Linux the bytes arrive exactly as the shell gave
// them"). /proc reports size 0 in stat, so the buffer grows until the read meets the end of file.

namespace glintfx::platform {
namespace {

constexpr const char *k_process_arguments_path = "/proc/self/cmdline";
constexpr std::size_t k_first_buffer_bytes = 4096U;

// The bytes read so far. It grows by doubling with new (std::nothrow): no STL member, so a refused
// heap is a value and nothing escapes from a noexcept function (GL-22, family A).
class byte_buffer {
  public:
    byte_buffer() noexcept = default;
    byte_buffer(const byte_buffer &) = delete;
    byte_buffer &operator=(const byte_buffer &) = delete;
    ~byte_buffer() { delete[] m_data; }

    [[nodiscard]] std::size_t free_bytes() const noexcept { return m_capacity - m_size; }
    [[nodiscard]] std::byte *free_space() noexcept { return m_data + m_size; }
    void add(std::size_t bytes) noexcept { m_size += bytes; }
    [[nodiscard]] std::span<const std::byte> bytes() const noexcept { return {m_data, m_size}; }

    // Doubles the capacity and keeps the bytes. False, and the buffer unchanged, when the heap
    // refuses.
    [[nodiscard]] bool grow() noexcept {
        const std::size_t next = m_capacity == 0 ? k_first_buffer_bytes : m_capacity * 2U;
        std::byte *const fresh = new (std::nothrow) std::byte[next];
        if (fresh == nullptr) {
            return false;
        }
        for (std::size_t index = 0; index < m_size; ++index) {
            fresh[index] = m_data[index];
        }
        delete[] m_data;
        m_data = fresh;
        m_capacity = next;
        return true;
    }

  private:
    std::byte *m_data = nullptr;
    std::size_t m_size = 0;
    std::size_t m_capacity = 0;
};

// Reads fd to its end into buffer. platform_failure on a read error; out_of_memory when the buffer
// cannot grow. A read interrupted by a signal is retried, not reported.
gltfx_rslt<void> read_to_end(int fd, byte_buffer &buffer) noexcept {
    for (;;) {
        if (buffer.free_bytes() == 0 && !buffer.grow()) {
            return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::out_of_memory));
        }
        const ssize_t got = ::read(fd, buffer.free_space(), buffer.free_bytes());
        if (got == 0) {
            return gltfx_rslt<void>::ok();
        }
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure));
        }
        buffer.add(static_cast<std::size_t>(got));
    }
}

} // namespace

gltfx_rslt<core::argument_list> read_argument_file(const char *path) noexcept {
    const int fd = ::open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return gltfx_rslt<core::argument_list>::err(gltfx_err(gltfx_err_code::platform_failure));
    }
    byte_buffer buffer;
    const gltfx_rslt<void> status = read_to_end(fd, buffer);
    // A close failure after a complete read carries nothing the caller can act on; the read's
    // own result is the one reported.
    static_cast<void>(::close(fd));
    if (status.has_error()) {
        return gltfx_rslt<core::argument_list>::err(status.err());
    }
    return core::argument_list_from_nul_separated(buffer.bytes());
}

gltfx_rslt<core::argument_list> system_arguments() noexcept {
    return read_argument_file(k_process_arguments_path);
}

} // namespace glintfx::platform
