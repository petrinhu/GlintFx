// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// sweep_status_tree_test.cpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, E5; checking cost fixed
// by D-WP1-0285, Emenda 3). The AA tree, alone, in two sizes and three orders (ascending,
// descending, shuffled with a fixed seed), each order inserted and then erased.
//
// N = 2^12: the complete check (levels, order, height) runs after EVERY operation.
// N = 2^16: the level rules run after every operation, by the LOCAL check: the tree logs the nodes
//   it writes, and the test checks each of them, its parent and its grandparent, found by a descent
//   from the root by key. The complete check (levels, order, height) runs every 1024 operations and
//   at the end of each phase. A level that is written outside the log is caught by the next
//   complete check, and the test says so ("a completa achou o que a local nao achou").
// Every operation also checks the predecessor and the successor of the moved key, by descent,
// against a std::set of the live keys. Counts per size, order and phase are printed (GL-40); a zero
// count is a failure. Wall time is information only: no assertion reads it. The limit of the test
// is 120 s (CMake, TIMEOUT).

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <print>
#include <set>
#include <string_view>
#include <utility>
#include <vector>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/sweep_status_tree.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace {

using glintfx::draw2d::aa_node;
using glintfx::draw2d::status_op;
using glintfx::draw2d::status_write_log;
using glintfx::draw2d::sweep_status_tree;

int g_cases = 0;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("sweep_status_tree_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// The key of segment x is keys[x]; keys are distinct, so the comparator never answers 0.
int by_key(const void *context, std::uint32_t x, std::uint32_t u) noexcept {
    const auto &keys = *static_cast<const std::vector<std::uint32_t> *>(context);
    return keys[x] < keys[u] ? -1 : 1;
}

constexpr std::size_t k_max_depth = 64; // no AA tree of 2^16 keys comes close; deeper is broken
constexpr std::size_t k_step_bound =
    256; // bound on any descent: a cycle in a broken tree stops here
constexpr std::size_t k_log_capacity =
    256; // writes per operation; an insert or erase writes about 3 log n

// The ONE rule set of a node (AA, Andersson 1993). The complete check and the local check both use
// it.
bool node_rules_ok(const sweep_status_tree &tree, std::uint32_t t) {
    const aa_node &n = tree.nodes.data[t];
    if (n.left == 0 && n.level != 1) {
        return false; // a node with no left child is a leaf: level 1
    }
    if (n.left != 0 && tree.nodes.data[n.left].level + 1 != n.level) {
        return false; // the left child is one level below
    }
    if (n.right != 0) {
        const std::uint8_t rl = tree.nodes.data[n.right].level;
        if (!(rl == n.level || rl + 1 == n.level)) {
            return false; // the right child is at the same level or one below
        }
        const std::uint32_t rr = tree.nodes.data[n.right].right;
        if (rr != 0 && tree.nodes.data[rr].level >= n.level) {
            return false; // the right grandchild is strictly below
        }
    }
    return true;
}

struct check_result {
    bool ok = true;
    std::size_t count = 0;
    std::size_t height = 0;
};

// Complete check of the whole tree: rules, in-order keys, and the depth of the deepest node. An
// explicit stack instead of recursion: each frame is a node, its depth, and whether its left side
// is already done. The stack never holds more than k_max_depth + 2 frames, because a frame deeper
// than k_max_depth fails the check when it is first read.
void walk(const sweep_status_tree &tree, std::uint32_t root, const std::vector<std::uint32_t> &keys,
          std::int64_t &last, check_result &result) {
    struct frame {
        std::uint32_t node = 0;
        std::size_t depth = 0;
        bool left_done = false;
    };
    std::array<frame, k_max_depth + 2> stack{};
    std::size_t top = 0;
    if (root != 0) {
        stack[top++] = frame{root, 1, false};
    }
    while (top > 0) {
        const frame current = stack[top - 1];
        if (current.depth > k_max_depth) {
            result.ok = false;
            return;
        }
        const aa_node &n = tree.nodes.data[current.node];
        if (!current.left_done) {
            if (current.depth > result.height) {
                result.height = current.depth;
            }
            if (!node_rules_ok(tree, current.node)) {
                result.ok = false;
            }
            stack[top - 1].left_done = true;
            if (n.left != 0) {
                stack[top++] = frame{n.left, current.depth + 1, false};
            }
            continue;
        }
        if (static_cast<std::int64_t>(keys[n.seg]) <= last) {
            result.ok = false;
        }
        last = static_cast<std::int64_t>(keys[n.seg]);
        ++result.count;
        --top;
        if (n.right != 0) {
            stack[top++] = frame{n.right, current.depth + 1, false};
        }
    }
}

// Complete check: sentinel untouched, rules and order everywhere, count, and height <= 2
// ceil(log2(N+1)).
check_result check_full(const sweep_status_tree &tree, std::size_t expected,
                        const std::vector<std::uint32_t> &keys) {
    check_result result;
    const aa_node &sentinel = tree.nodes.data[0];
    if (sentinel.level != 0 || sentinel.left != 0 || sentinel.right != 0) {
        result.ok = false;
    }
    std::int64_t last = -1;
    walk(tree, tree.root, keys, last, result);
    if (result.count != expected) {
        result.ok = false;
    }
    std::size_t bound = 0;
    while ((std::size_t{1} << bound) < expected + 1) {
        ++bound;
    }
    if (result.height > 2 * bound) {
        result.ok = false;
    }
    return result;
}

// The root-to-node path of the node that holds seg, found by descent by key. False when it is not
// reached by the descent, or when the path is too deep.
struct path_t {
    std::uint32_t node[k_max_depth]{};
    std::size_t size = 0;
};

bool find_path(const sweep_status_tree &tree, const std::vector<std::uint32_t> &keys,
               std::uint32_t seg, path_t &path) {
    path.size = 0;
    const std::uint32_t key = keys[seg];
    std::uint32_t t = tree.root;
    while (t != 0) {
        if (path.size == k_max_depth) {
            return false;
        }
        path.node[path.size] = t;
        ++path.size;
        const aa_node &n = tree.nodes.data[t];
        if (n.seg == seg) {
            return true;
        }
        t = (key < keys[n.seg]) ? n.left : n.right;
    }
    return false;
}

struct phase_tally {
    std::size_t ops = 0;          // operations of this phase
    std::size_t local_checks = 0; // operations that ran the local check (must equal ops)
    std::size_t local_nodes = 0;  // nodes checked by the local check: written, parent, grandparent
    std::size_t full_checks = 0;  // complete checks: every period, and at the end of the phase
};

struct tally {
    phase_tally phase[2]; // 0 = insertion, 1 = removal
    std::size_t ops = 0;  // operations of the whole cycle: decides the 1024 boundary
    std::uint64_t visits = 0;
    std::size_t max_height = 0;
};

constexpr std::size_t k_insert = 0;
constexpr std::size_t k_remove = 1;

// Local check (N = 2^16 and N = 2^12): every node the operation wrote, and its parent and
// grandparent, are checked with the same rules. A written node that the descent by key does not
// reach is a failure. A node with level 0 is a freed node: it was written in this operation, and
// its parent was written too.
bool check_local(const sweep_status_tree &tree, const std::vector<std::uint32_t> &keys,
                 const status_write_log &log, phase_tally &pt) {
    if (log.overflow) {
        return false;
    }
    for (std::size_t i = 0; i < log.count; ++i) {
        const std::uint32_t w = log.indices[i];
        if (w == 0) {
            return false; // the sentinel is never written
        }
        const aa_node &n = tree.nodes.data[w];
        if (n.level == 0) {
            continue;
        }
        path_t p;
        if (!find_path(tree, keys, n.seg, p) || p.node[p.size - 1] != w) {
            return false;
        }
        for (std::size_t k = 0; k < 3 && k < p.size; ++k) {
            ++pt.local_nodes;
            if (!node_rules_ok(tree, p.node[p.size - 1 - k])) {
                return false;
            }
        }
    }
    return true;
}

// Predecessor and successor of key k by descent from the root, against the std::set of live keys.
// k may or may not be in the tree: the descent stops at a missing child, and it is bounded.
bool check_neighbours(const sweep_status_tree &tree, const std::vector<std::uint32_t> &keys,
                      const std::set<std::uint32_t> &live, std::uint32_t k) {
    bool has_pred = false;
    bool has_succ = false;
    std::uint32_t pred = 0;
    std::uint32_t succ = 0;
    std::size_t steps = 0;
    std::uint32_t t = tree.root;
    while (t != 0) {
        if (++steps > k_step_bound) {
            return false;
        }
        const aa_node &n = tree.nodes.data[t];
        const std::uint32_t nk = keys[n.seg];
        if (nk < k) {
            pred = nk;
            has_pred = true;
            t = n.right;
        } else {
            t = n.left;
        }
    }
    t = tree.root;
    steps = 0;
    while (t != 0) {
        if (++steps > k_step_bound) {
            return false;
        }
        const aa_node &n = tree.nodes.data[t];
        const std::uint32_t nk = keys[n.seg];
        if (nk > k) {
            succ = nk;
            has_succ = true;
            t = n.left;
        } else {
            t = n.right;
        }
    }
    const auto it = live.lower_bound(k);
    const bool want_pred = it != live.begin();
    const bool want_succ = live.upper_bound(k) != live.end();
    if (want_pred != has_pred || want_succ != has_succ) {
        return false;
    }
    if (want_pred && *std::prev(it) != pred) {
        return false;
    }
    if (want_succ && *live.upper_bound(k) != succ) {
        return false;
    }
    return true;
}

// Runs the checks that one operation owes: local always, neighbours always, complete when due.
// Returns false and says which check broke.
bool check_step(const sweep_status_tree &tree, const std::vector<std::uint32_t> &keys,
                const std::set<std::uint32_t> &live, const status_write_log &log, std::uint32_t k,
                std::size_t live_count, std::size_t phase_index, std::size_t period, tally &t) {
    phase_tally &pt = t.phase[phase_index];
    ++pt.local_checks;
    if (!check_local(tree, keys, log, pt)) {
        std::println("sweep_status_tree_test: N={} fase={} operacao={}: conferencia LOCAL pegou",
                     keys.size(), phase_index == k_insert ? "insercao" : "remocao", t.ops);
        return false;
    }
    if (!check_neighbours(tree, keys, live, k)) {
        std::println(
            "sweep_status_tree_test: N={} fase={} operacao={}: antecessor ou sucessor diverge",
            keys.size(), phase_index == k_insert ? "insercao" : "remocao", t.ops);
        return false;
    }
    if (t.ops % period == 0) {
        const check_result r = check_full(tree, live_count, keys);
        ++pt.full_checks;
        if (r.height > t.max_height) {
            t.max_height = r.height;
        }
        if (!r.ok) {
            std::println(
                "sweep_status_tree_test: N={} fase={} operacao={}: a completa achou o que a "
                "local nao achou (escrita sem registro, ou ordem/altura)",
                keys.size(), phase_index == k_insert ? "insercao" : "remocao", t.ops);
            return false;
        }
    }
    return true;
}

// Complete check at the end of a phase, which is always run.
bool phase_end(const sweep_status_tree &tree, const std::vector<std::uint32_t> &keys,
               std::size_t live_count, std::size_t phase_index, tally &t) {
    const check_result r = check_full(tree, live_count, keys);
    ++t.phase[phase_index].full_checks;
    if (r.height > t.max_height) {
        t.max_height = r.height;
    }
    if (!r.ok) {
        std::println("sweep_status_tree_test: N={} fim da fase={}: completa falhou", keys.size(),
                     phase_index == k_insert ? "insercao" : "remocao");
    }
    return r.ok;
}

std::uint32_t lcg_next(std::uint32_t &state, std::uint32_t modulus) {
    state = state * 1664525U + 1013904223U;
    return (state >> 8U) % modulus;
}

// One full cycle of one order: insert every id, then erase them in the same order.
bool run_order(const std::vector<std::uint32_t> &order, const std::vector<std::uint32_t> &keys,
               std::size_t period, tally &t) {
    const glintfx::draw2d::batch_allocator allocator = glintfx::draw2d::default_batch_allocator();
    std::array<std::uint32_t, k_log_capacity> buffer{};
    status_write_log log;
    log.indices = buffer.data();
    log.capacity = buffer.size();
    sweep_status_tree tree{};
    tree.log = &log;
    if (!glintfx::draw2d::status_init(allocator, tree)) {
        return false;
    }
    const glintfx::draw2d::status_order tree_order{by_key, &keys};
    std::set<std::uint32_t> live;
    std::size_t live_count = 0;
    bool ok = true;
    for (std::uint32_t seg : order) {
        log.count = 0;
        log.overflow = false;
        if (glintfx::draw2d::status_insert(allocator, tree, seg, tree_order) != status_op::ok) {
            ok = false;
            break;
        }
        live.insert(keys[seg]);
        ++live_count;
        ++t.ops;
        ++t.phase[k_insert].ops;
        if (!check_step(tree, keys, live, log, keys[seg], live_count, k_insert, period, t)) {
            ok = false;
            break;
        }
    }
    ok = ok && phase_end(tree, keys, live_count, k_insert, t);
    for (std::size_t i = 0; ok && i < order.size(); ++i) {
        const std::uint32_t seg = order[i];
        log.count = 0;
        log.overflow = false;
        if (glintfx::draw2d::status_erase(tree, seg, tree_order) != status_op::ok) {
            ok = false;
            break;
        }
        live.erase(keys[seg]);
        --live_count;
        ++t.ops;
        ++t.phase[k_remove].ops;
        if (!check_step(tree, keys, live, log, keys[seg], live_count, k_remove, period, t)) {
            ok = false;
            break;
        }
    }
    ok = ok && phase_end(tree, keys, live_count, k_remove, t);
    t.visits += tree.visits;
    glintfx::draw2d::status_release(allocator, tree);
    return ok;
}

// GL-40, per phase: a phase of an order that counted zero in any counter reproves. The sums over
// the phases do not catch that: one phase at zero is hidden by the other.
bool phase_counted(const phase_tally &pt, std::size_t count) {
    return pt.ops == count && pt.local_checks == pt.ops && pt.local_nodes > 0 && pt.full_checks > 0;
}

// One size: the three orders, each timed (information only), with the counts printed per phase.
bool run_size(std::size_t count, std::size_t period) {
    std::vector<std::uint32_t> keys(count);
    for (std::size_t i = 0; i < count; ++i) {
        keys[i] = static_cast<std::uint32_t>(i) * 3U + 7U; // distinct, increasing with the id
    }
    std::vector<std::uint32_t> ascending(count);
    std::vector<std::uint32_t> descending(count);
    for (std::size_t i = 0; i < count; ++i) {
        ascending[i] = static_cast<std::uint32_t>(i);
        descending[i] = static_cast<std::uint32_t>(count - 1 - i);
    }
    std::vector<std::uint32_t> shuffled = ascending;
    std::uint32_t state = 31337U;
    for (std::size_t i = count - 1; i > 0; --i) {
        const std::size_t j = lcg_next(state, static_cast<std::uint32_t>(i + 1));
        std::swap(shuffled[i], shuffled[j]);
    }
    const std::vector<std::vector<std::uint32_t> *> orders{&ascending, &descending, &shuffled};
    const char *names[] = {"crescente", "decrescente", "embaralhada"};

    tally total;
    bool all_ok = true;
    for (std::size_t o = 0; o < orders.size(); ++o) {
        tally t;
        const auto start = std::chrono::steady_clock::now();
        const bool ok = run_order(*orders[o], keys, period, t);
        const auto seconds =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - start);
        std::println("sweep_status_tree_test: N={} ordem={} ok={} insercao: operacoes={} "
                     "conferencias_locais={} "
                     "nos_locais={} completas={} | remocao: operacoes={} conferencias_locais={} "
                     "nos_locais={} "
                     "completas={} | tempo_s={:.2f} (so informacao)",
                     count, names[o], ok, t.phase[k_insert].ops, t.phase[k_insert].local_checks,
                     t.phase[k_insert].local_nodes, t.phase[k_insert].full_checks,
                     t.phase[k_remove].ops, t.phase[k_remove].local_checks,
                     t.phase[k_remove].local_nodes, t.phase[k_remove].full_checks, seconds.count());
        all_ok = all_ok && ok;
        for (std::size_t p = 0; p < 2; ++p) {
            const char *phase_name = p == k_insert ? "insercao" : "remocao";
            count_case(phase_counted(t.phase[p], count),
                       std::format("AA: N={} ordem={} fase={}: contagem por fase zero", count,
                                   names[o], phase_name));
        }
        for (std::size_t p = 0; p < 2; ++p) {
            total.phase[p].ops += t.phase[p].ops;
            total.phase[p].local_checks += t.phase[p].local_checks;
            total.phase[p].local_nodes += t.phase[p].local_nodes;
            total.phase[p].full_checks += t.phase[p].full_checks;
        }
        total.ops += t.ops;
        total.visits += t.visits;
        if (t.max_height > total.max_height) {
            total.max_height = t.max_height;
        }
    }
    std::println(
        "sweep_status_tree_test: N={} total operacoes={} conferencias_locais={} nos_locais={} "
        "completas={} periodo_completa={} visitas={} altura_maxima={}",
        count, total.ops, total.phase[0].local_checks + total.phase[1].local_checks,
        total.phase[0].local_nodes + total.phase[1].local_nodes,
        total.phase[0].full_checks + total.phase[1].full_checks, period, total.visits,
        total.max_height);
    const std::size_t all_ops = total.phase[0].ops + total.phase[1].ops;
    const std::size_t all_local = total.phase[0].local_checks + total.phase[1].local_checks;
    const std::size_t all_nodes = total.phase[0].local_nodes + total.phase[1].local_nodes;
    const std::size_t all_full = total.phase[0].full_checks + total.phase[1].full_checks;
    count_case(all_ok, "AA: invariante, ordem e altura conferidas no tamanho e nas tres ordens");
    count_case(all_local == all_ops && all_ops == 2 * count * orders.size(),
               "AA: uma conferencia local por operacao");
    count_case(all_nodes > 0, "AA: nos locais conferidos nao zero");
    count_case(all_full >= all_ops / period && all_full > 0,
               "AA: checagens completas no periodo e no fim");
    count_case(total.visits > 0, "AA: contador de visitas nao zero");
    return all_ok;
}

} // namespace

GLINTFX_TEST(sweep_status_tree_test_main) {
    // 2^12: the complete check after every operation (period 1), as the order of D-WP1-0285,
    // item 1.
    run_size(std::size_t{1} << 12, 1);
    // 2^16: the local check after every operation; the complete check every 1024 operations.
    run_size(std::size_t{1} << 16, 1024);
    std::println("sweep_status_tree_test: casos={}", g_cases);
    GLINTFX_CHECK(g_cases > 0);
}

// The visit counter against a value worked out by hand from the AA definition, for three keys
// inserted in ascending order 1, 2, 3 (segments 0, 1, 2):
//   insert 0 into the empty tree: no node is visited, 0 visits.
//   insert 1: the descent visits the root (segment 0) and goes right into an empty slot, 1 visit.
//     The rebalance does nothing: the root has no left child and no level-2 grandchild. The tree is
//     root 0 with right child 1.
//   insert 2: the descent visits the root (0) and node 1, then goes right into an empty slot, 2
//     visits. The split at the root rotates left (its right child and grandchild are both level 1),
//     so the root becomes segment 1 (key 2), with children 0 and 2.
//   total: 0 + 1 + 2 = 3 visits, and the root is segment 1. The value is written here, not read
//   from the program: a counter that stops counting makes this case red.
GLINTFX_TEST(sweep_status_tree_visits_by_hand) {
    const std::vector<std::uint32_t> keys = {1, 2, 3};
    const glintfx::draw2d::status_order order{by_key, &keys};
    const glintfx::draw2d::batch_allocator allocator = glintfx::draw2d::default_batch_allocator();
    sweep_status_tree tree;
    count_case(glintfx::draw2d::status_init(allocator, tree), "visitas a mao: arvore criada");
    count_case(tree.visits == 0, "visitas a mao: zero visitas antes da primeira insercao");
    for (std::uint32_t seg = 0; seg < 3; ++seg) {
        count_case(glintfx::draw2d::status_insert(allocator, tree, seg, order) == status_op::ok,
                   "visitas a mao: insercao ok");
    }
    count_case(tree.visits == 3, "visitas a mao: 0 + 1 + 2 = 3 nos visitados nas tres insercoes");
    count_case(tree.nodes.data[tree.root].seg == 1,
               "visitas a mao: raiz e o segmento da chave 2 apos a rotacao");
    glintfx::draw2d::status_release(allocator, tree);
}
