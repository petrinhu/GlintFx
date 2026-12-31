// SPDX-License-Identifier: AGPL-3.0-or-later
#include "wire_relay_connection_set.hpp"

#include "../checked_stdio.hpp"
#include "wire_capture_verdict.hpp"
#include "wire_error_injector.hpp"
#include "wire_fd_plan.hpp"
#include "wire_frame_writer.hpp"
#include "wire_message.hpp"
#include "wire_object_table.hpp"
#include "wire_transport.hpp"

#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace glintfx::test::wire_relay {

void pending_fds::push(const std::vector<int> &fds) {
    for (const int fd : fds) {
        m_queue.push_back(fd);
    }
}

pending_fds::~pending_fds() {
    for (const int fd : m_queue) {
        (void)::close(fd);
    }
}

std::vector<int> pending_fds::take(std::size_t count) {
    std::vector<int> out;
    while (count > 0 && !m_queue.empty()) {
        out.push_back(m_queue.front());
        m_queue.pop_front();
        --count;
    }
    return out;
}

namespace {

// Every message one read completed, in order.
std::vector<decoded_message> take_ready_messages(wire_decoder &decoder) {
    std::vector<decoded_message> batch;
    while (decoder.poll() == decode_outcome::message_ready) {
        std::optional<decoded_message> message = decoder.take_message();
        if (!message) {
            break;
        }
        batch.push_back(std::move(*message));
    }
    return batch;
}

// Each message's modelled descriptor count, read against a COPY of the object table that observes
// the batch in order: a create_pool on a wl_shm bound earlier in the same batch is modelled.
std::vector<std::optional<std::size_t>> batch_demands(const wire_object_table &table,
                                                      const std::vector<decoded_message> &batch,
                                                      wire_direction direction) {
    wire_object_table ahead = table;
    std::vector<std::optional<std::size_t>> demands;
    demands.reserve(batch.size());
    for (const decoded_message &message : batch) {
        demands.push_back(fd_argument_count(ahead.interface_of(message.header.object_id),
                                            message.header.opcode, direction));
        (void)ahead.observe(message, direction == wire_direction::from_client);
    }
    return demands;
}

// WIRE-RELAY-FD-PASSTHROUGH-fix1 (D-W8-F13): the descriptors of one batch, by wire_fd_plan.hpp. A
// doubt is never silent: a descriptor the capture cannot attribute, or a modelled one missing, is
// printed (stderr, a line of its own: run_compositor.sh and check_isolation.sh parse stdout).
fd_plan plan_batch(const wire_relay_pipeline &pipe, const std::vector<decoded_message> &batch,
                   const pending_fds &fds, wire_direction direction) {
    fd_plan plan = plan_fd_shares(batch_demands(pipe.table, batch, direction), fds.size());
    std::size_t doubtful = 0;
    for (const fd_share &share : plan.shares) {
        doubtful += (!share.certain && share.count > 0) ? 1U : 0U;
    }
    if (doubtful > 0 || plan.missing > 0) {
        glintfx::container_fixture::checked_fprintf(
            stderr,
            "wire_relay: descritores sem atribuicao certa=%zu faltando=%zu (a captura nao "
            "adivinha; o fio segue na ordem)\n",
            doubtful, plan.missing);
    }
    return plan;
}

void close_all(const std::vector<int> &fds) {
    for (const int fd : fds) {
        (void)::close(fd);
    }
}

// What one read completed and is still to be written to the other side, as one block.
struct pending_write {
    std::vector<std::uint8_t> bytes;
    std::vector<int> fds;
};

// Writes the pending block in one sendmsg(), then closes the relay's own copies of its
// descriptors: sendmsg() already gave `target` its own, and the snapshot atom holds a
// duplicate of whatever it needs - nothing here may outlive the write.
void flush_pending(const wire_transport &target, pending_write &pending) {
    if (pending.bytes.empty()) {
        return;
    }
    target.write_once(pending.bytes.data(), pending.bytes.size(), pending.fds);
    close_all(pending.fds);
    pending.bytes.clear();
    pending.fds.clear();
}

// Queues the message byte-exact (encode_raw is the proven-lossless inverse of decode) with the
// descriptors it carries. ONE write per read batch, never one per message: what a side sent in
// one write reaches the other side in one write. A write per message split a key press from its
// release, and the client could read the press alone (a_short_tap_is_counted_and_not_down).
void queue_message(const wire_transport &target, pending_write &pending,
                   const decoded_message &message, const std::vector<int> &message_fds) {
    if (pending.fds.size() + message_fds.size() > wire_transport::max_fds_per_read) {
        flush_pending(target, pending);
    }
    for (const std::uint8_t byte : encode_raw(message)) {
        pending.bytes.push_back(byte);
    }
    for (const int fd : message_fds) {
        pending.fds.push_back(fd);
    }
}

// Client -> upstream: rule-checked (R1/R2). Returns false when the
// session must end (a protocol violation just injected the error and
// closed both sides).
bool forward_client_message(active_connection &conn, pending_write &pending,
                            const decoded_message &message, const fd_share &share) {
    relay_session &session = conn.session;
    // Descriptors first, then the snapshot copies what a commit
    // presents - BEFORE anything is forwarded: once the compositor can
    // read the commit, the client may reuse the buffer. A share that is
    // not certain goes on the wire but never to the snapshot (D-W8-F13).
    const std::vector<int> message_fds = session.client_state.fds.take(share.count);
    const std::vector<int> no_fds;
    session.pipe.snapshot.observe(message,
                                  session.pipe.table.interface_of(message.header.object_id),
                                  share.certain ? message_fds : no_fds);
    const std::optional<rule_violation> violation =
        observe_and_evaluate(session.pipe, message, true);
    const wire_transport upstream(conn.upstream_fd);
    if (!violation) {
        queue_message(upstream, pending, message, message_fds);
        return true;
    }
    // Everything accepted before the violation still reaches the compositor.
    flush_pending(upstream, pending);
    reject_client_message(conn, *violation, message_fds);
    return false;
}

void fill_unix_addr(struct sockaddr_un &addr, const std::string &path) {
    std::memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, path.c_str(), sizeof(addr.sun_path) - 1);
}

// -1 on failure (never aborts the process - a montante indisponivel
// para UM cliente novo nao pode derrubar as conexoes ja em curso).
int connect_upstream(const std::string &path) {
    const int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        std::perror("wire_relay: socket(upstream)");
        return -1;
    }
    struct sockaddr_un addr;
    fill_unix_addr(addr, path);
    if (::connect(fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) != 0) {
        std::perror("wire_relay: connect(upstream)");
        (void)::close(fd);
        return -1;
    }
    return fd;
}

struct poll_entry_meta {
    active_connection *conn; // nullptr = o proprio listen_fd
    bool is_client;          // ignorado quando conn == nullptr
};

// Acrescenta, para uma conexao ainda aberta em pelo menos uma
// direcao, uma entrada por direcao ABERTA aos dois vetores paralelos
// (mesmo idioma que poll_two() de A3b ja usava para uma sessao so).
void append_connection_poll_entries(active_connection &conn, std::vector<struct pollfd> &fds,
                                    std::vector<poll_entry_meta> &meta) {
    if (conn.client_open) {
        fds.push_back({conn.client_fd, POLLIN, 0});
        meta.push_back({&conn, true});
    }
    if (conn.upstream_open) {
        fds.push_back({conn.upstream_fd, POLLIN, 0});
        meta.push_back({&conn, false});
    }
}

void build_poll_lists(const relay_endpoints &endpoints, const connection_list &connections,
                      std::vector<struct pollfd> &out_fds, std::vector<poll_entry_meta> &out_meta) {
    out_fds.push_back({endpoints.listen_fd, POLLIN, 0});
    out_meta.push_back({nullptr, false});
    for (const std::unique_ptr<active_connection> &conn : connections) {
        append_connection_poll_entries(*conn, out_fds, out_meta);
    }
}

bool entry_ready(const struct pollfd &pfd) {
    // NOLINTNEXTLINE(bugprone-signed-bitwise) reason: poll(2) types these flags as signed
    return (pfd.revents & (POLLIN | POLLHUP | POLLERR)) != 0;
}

void dispatch_one_entry(const struct pollfd &pfd, const poll_entry_meta &entry,
                        const relay_endpoints &endpoints, connection_list &connections) {
    if (!entry_ready(pfd)) {
        return;
    }
    if (entry.conn == nullptr) {
        accept_new_connection(endpoints, connections);
        return;
    }
    if (entry.is_client) {
        pump_client_direction(*entry.conn);
    } else {
        pump_upstream_direction(*entry.conn);
    }
}

void dispatch_ready_entries(const std::vector<struct pollfd> &fds,
                            const std::vector<poll_entry_meta> &meta,
                            const relay_endpoints &endpoints, connection_list &connections) {
    for (std::size_t i = 0; i < fds.size(); ++i) {
        dispatch_one_entry(fds[i], meta[i], endpoints, connections);
    }
}

// QA-SCREEN-CAPTURE P1: when capture is on, saves the connection's
// last committed frames and prints the verdict line - a SEPARATE line
// from "connection closed", whose format run_compositor.sh and
// check_isolation.sh parse and which stays untouched.
void save_and_report_capture(const relay_endpoints &endpoints, const active_connection &conn) {
    if (endpoints.capture_dir.empty()) {
        return;
    }
    const capture_report report = save_session_frames(
        conn.session.pipe.snapshot, capture_target{endpoints.capture_dir, conn.serial});
    glintfx::container_fixture::checked_fprintf(stdout, "%s\n",
                                                describe_capture(report, conn.serial).c_str());
    (void)std::fflush(stdout);
}

void remove_finished_connections(const relay_endpoints &endpoints, connection_list &connections) {
    connections.erase(std::remove_if(connections.begin(), connections.end(),
                                     [&endpoints](const std::unique_ptr<active_connection> &conn) {
                                         if (!connection_finished(*conn)) {
                                             return false;
                                         }
                                         save_and_report_capture(endpoints, *conn);
                                         close_and_report(*conn);
                                         return true;
                                     }),
                      connections.end());
}

// Running number of accepted connections; the relay is one poll()
// loop, one thread - a plain counter is enough.
std::size_t next_connection_serial() {
    static std::size_t last_serial = 0;
    return ++last_serial;
}

} // namespace

void reject_client_message(active_connection &conn, const rule_violation &violation,
                           const std::vector<int> &message_fds) {
    // Whatever descriptors the rejected message carried are the
    // relay's to close: nothing is forwarded. Today's R1/R2 only fire
    // on messages that carry none, but that lives in two other files.
    close_all(message_fds);
    ++conn.session.stats.violations;
    const wire_transport client(conn.client_fd);
    const wire_transport upstream(conn.upstream_fd);
    const std::vector<std::uint8_t> error_bytes =
        encode_display_error(violation, "protocol error injected by wire_relay");
    client.write_once(error_bytes.data(), error_bytes.size(), {});
    client.shutdown_write();
    upstream.shutdown_write();
}

void pump_client_direction(active_connection &conn) {
    const wire_transport client(conn.client_fd);
    const wire_transport upstream(conn.upstream_fd);
    const wire_transport::read_result chunk = client.read_once();
    if (chunk.control_truncated) {
        glintfx::container_fixture::checked_fprintf(
            stderr, "wire_relay: control truncated from client, closing\n");
        conn.client_open = false;
        return;
    }
    if (chunk.end_of_file) {
        upstream.shutdown_write();
        conn.client_open = false;
        return;
    }
    conn.session.client_state.decoder.feed(chunk.bytes.data(), chunk.bytes.size());
    conn.session.client_state.fds.push(chunk.fds);

    const std::vector<decoded_message> batch =
        take_ready_messages(conn.session.client_state.decoder);
    const fd_plan plan = plan_batch(conn.session.pipe, batch, conn.session.client_state.fds,
                                    wire_direction::from_client);
    pending_write pending;
    for (std::size_t i = 0; i < batch.size(); ++i) {
        ++conn.session.stats.messages_from_client;
        if (!forward_client_message(conn, pending, batch[i], plan.shares[i])) {
            conn.client_open = false;
            return;
        }
    }
    flush_pending(upstream, pending);
}

void pump_upstream_direction(active_connection &conn) {
    const wire_transport upstream(conn.upstream_fd);
    const wire_transport client(conn.client_fd);
    const wire_transport::read_result chunk = upstream.read_once();
    if (chunk.control_truncated) {
        glintfx::container_fixture::checked_fprintf(
            stderr, "wire_relay: control truncated from upstream, closing\n");
        conn.upstream_open = false;
        return;
    }
    if (chunk.end_of_file) {
        client.shutdown_write();
        conn.upstream_open = false;
        return;
    }
    conn.session.upstream_state.decoder.feed(chunk.bytes.data(), chunk.bytes.size());
    conn.session.upstream_state.fds.push(chunk.fds);

    const std::vector<decoded_message> batch =
        take_ready_messages(conn.session.upstream_state.decoder);
    const fd_plan plan = plan_batch(conn.session.pipe, batch, conn.session.upstream_state.fds,
                                    wire_direction::from_compositor);
    pending_write pending;
    for (std::size_t i = 0; i < batch.size(); ++i) {
        ++conn.session.stats.messages_from_upstream;
        const std::vector<int> message_fds =
            conn.session.upstream_state.fds.take(plan.shares[i].count);
        (void)observe_and_evaluate(conn.session.pipe, batch[i],
                                   false); // never violates this direction
        queue_message(client, pending, batch[i], message_fds);
    }
    flush_pending(client, pending);
}

bool connection_finished(const active_connection &conn) {
    return !conn.client_open && !conn.upstream_open;
}

void close_and_report(const active_connection &conn) {
    glintfx::container_fixture::checked_fprintf(
        stdout,
        "wire_relay: connection closed - %zu message(s) from client, %zu from upstream, %zu "
        "violation(s)\n",
        conn.session.stats.messages_from_client, conn.session.stats.messages_from_upstream,
        conn.session.stats.violations);
    (void)std::fflush(stdout);
    (void)::close(conn.upstream_fd);
    (void)::close(conn.client_fd);
}

void accept_new_connection(const relay_endpoints &endpoints, connection_list &connections) {
    const int client_fd = ::accept(endpoints.listen_fd, nullptr, nullptr);
    if (client_fd < 0) {
        std::perror("wire_relay: accept");
        return;
    }
    // D-A2 (docs/plano-w7c.md SS3.A): uma conexao a montante NOVA e
    // PROPRIA para este cliente - nunca compartilhada com outra
    // conexao ja ativa, mesmo padrao que serve_one_client() de A3b ja
    // seguia por sessao.
    const int upstream_fd = connect_upstream(endpoints.upstream_path);
    if (upstream_fd < 0) {
        glintfx::container_fixture::checked_fprintf(
            stderr, "wire_relay: falha ao conectar montante para cliente novo, recusando-o\n");
        (void)::close(client_fd);
        return;
    }
    auto conn = std::make_unique<active_connection>();
    conn->client_fd = client_fd;
    conn->upstream_fd = upstream_fd;
    conn->serial = next_connection_serial();
    connections.push_back(std::move(conn));
}

void run_relay_cycle(const relay_endpoints &endpoints, connection_list &connections) {
    std::vector<struct pollfd> fds;
    std::vector<poll_entry_meta> meta;
    build_poll_lists(endpoints, connections, fds, meta);
    if (::poll(fds.data(), static_cast<nfds_t>(fds.size()), -1) < 0) {
        std::perror("wire_relay: poll");
        return;
    }
    dispatch_ready_entries(fds, meta, endpoints, connections);
    remove_finished_connections(endpoints, connections);
}

} // namespace glintfx::test::wire_relay
