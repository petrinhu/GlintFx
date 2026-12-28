// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <memory>
#include <new>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/gl/gfx_option.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "core/heap_c.hpp"
#include "draw2d/gl_load_refusal.hpp"
#include "draw2d/renderer_2d_impl.hpp"
#include "gl_functions.hpp"
#include "platform/gl/gl_context_access.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// renderer_2d_facade_refusal_test.cpp - the refusals of gltfx_renderer_2d::open() that come before
// anything is made, proved over a LINK SEAM (GODS_LAWS.md GL-09 rule 6, GL-20, GL-22, GL-27). The
// public handle is recompiled from renderer_2d_facade.cpp into this test, and everything it
// forward to is a fake below. Each fake counts how many times it was called, so the test reads the
// two things the promise of renderer_2d.hpp says: no GL object is made and no GL function is loaded
// for a refused call.
//
// The third thing the promise says, "none of its memory is kept", is COUNTED, not inferred, through
// the two heaps the library grows on: the operator new of this binary (the heap ledger below
// replaces operator new and operator delete) and the C heap, which the library reaches only through
// core/heap_c.hpp (the seam this test defines and counts, and check_c_heap_confined.py proves that
// nothing else in src/ reaches it). After each refusal, and once the caller lets go of the error,
// both counts must be where they were before the call. The positive control keeps 4096 bytes on the
// operator new heap and 1024 on the C heap, so both counters are seen to count a kept block
// (GL-40).
//
// A DECLARED DOWNGRADE (GL-09 rule 6): this is the seam of the decision, not the library end to
// end. No window is opened and no GL is run. The refusal by name on a real context is cells C14 and
// C17 of draw2d_shapes_parity_test.
//
// The chain display -> window -> context is opened through the fakes of their own open(). Each fake
// builds its handle with a null impl, which is safe because nothing here dereferences it.

using glintfx::gltfx_display;
using glintfx::gltfx_err;
using glintfx::gltfx_err_code;
using glintfx::gltfx_frame_2d_report;
using glintfx::gltfx_gl_context;
using glintfx::gltfx_gl_context_desc;
using glintfx::gltfx_renderer_2d;
using glintfx::gltfx_renderer_2d_desc;
using glintfx::gltfx_rslt;
using glintfx::gltfx_window;
using glintfx::gltfx_window_desc;
using glintfx::renderer_2d_impl;

// The operator new heap ledger. Every allocation adds its size to the live bytes; every release
// takes it back. A header in front of each block keeps the size, so the release knows what it gives
// back. The header is as large as the strictest alignment, so the block handed out keeps it.
namespace {

constexpr std::size_t ledger_header = alignof(std::max_align_t);
std::atomic<std::size_t> ledger_live_bytes{0};

void *ledger_allocate(std::size_t size) noexcept {
    void *raw = std::calloc(1, size + ledger_header);
    if (raw == nullptr) {
        return nullptr;
    }
    *static_cast<std::size_t *>(raw) = size;
    ledger_live_bytes.fetch_add(size, std::memory_order_relaxed);
    return static_cast<char *>(raw) + ledger_header;
}

void ledger_release(void *block) noexcept {
    if (block == nullptr) {
        return;
    }
    void *raw = static_cast<char *>(block) - ledger_header;
    ledger_live_bytes.fetch_sub(*static_cast<std::size_t *>(raw), std::memory_order_relaxed);
    std::free(raw);
}

std::size_t live_bytes() { return ledger_live_bytes.load(std::memory_order_relaxed); }

// The block the valid control keeps: the fake create() below holds it while the renderer lives.
std::unique_ptr<char[]> kept_by_create;

} // namespace

// The replacements are global, so the library's own allocations, made through this executable's
// operator new, are counted too.
void *operator new(std::size_t size) {
    void *block = ledger_allocate(size);
    if (block == nullptr) {
        throw std::bad_alloc();
    }
    return block;
}
void *operator new[](std::size_t size) { return ::operator new(size); }
void *operator new(std::size_t size, const std::nothrow_t &) noexcept {
    return ledger_allocate(size);
}
void *operator new[](std::size_t size, const std::nothrow_t &) noexcept {
    return ledger_allocate(size);
}
void operator delete(void *block) noexcept { ledger_release(block); }
void operator delete[](void *block) noexcept { ledger_release(block); }
void operator delete(void *block, std::size_t) noexcept { ledger_release(block); }
void operator delete[](void *block, std::size_t) noexcept { ledger_release(block); }
void operator delete(void *block, const std::nothrow_t &) noexcept { ledger_release(block); }
void operator delete[](void *block, const std::nothrow_t &) noexcept { ledger_release(block); }

// The C heap ledger: the seam of core/heap_c.hpp, defined here, counted the same way. realloc keeps
// the old block when it fails, and this ledger keeps the old count with it.
namespace {

constexpr std::size_t c_ledger_header = alignof(std::max_align_t);
std::atomic<std::size_t> c_ledger_live_bytes{0};

// The block the valid control keeps on the C heap: the fake create() below holds it.
void *kept_c_block = nullptr;

std::size_t c_live_bytes() { return c_ledger_live_bytes.load(std::memory_order_relaxed); }

} // namespace

namespace glintfx::heap_c {

void *reallocate(void *block, std::size_t bytes) noexcept {
    void *old_raw = block == nullptr ? nullptr : static_cast<char *>(block) - c_ledger_header;
    const std::size_t old_bytes = old_raw == nullptr ? 0 : *static_cast<std::size_t *>(old_raw);
    void *raw = std::realloc(old_raw, bytes + c_ledger_header);
    if (raw == nullptr) {
        return nullptr; // the old block is still allocated, and still counted
    }
    *static_cast<std::size_t *>(raw) = bytes;
    c_ledger_live_bytes.fetch_add(bytes, std::memory_order_relaxed);
    c_ledger_live_bytes.fetch_sub(old_bytes, std::memory_order_relaxed);
    return static_cast<char *>(raw) + c_ledger_header;
}

void release(void *block) noexcept {
    if (block == nullptr) {
        return;
    }
    void *raw = static_cast<char *>(block) - c_ledger_header;
    c_ledger_live_bytes.fetch_sub(*static_cast<std::size_t *>(raw), std::memory_order_relaxed);
    std::free(raw);
}

} // namespace glintfx::heap_c

namespace {

// Both heaps at one moment: what a refusal must leave exactly where it found it.
struct heap_mark {
    std::size_t operator_new_bytes;
    std::size_t c_heap_bytes;
};

heap_mark mark_heap() { return heap_mark{live_bytes(), c_live_bytes()}; }

bool heap_is_as_marked(const heap_mark &mark) {
    return live_bytes() == mark.operator_new_bytes && c_live_bytes() == mark.c_heap_bytes;
}

// What the fakes count, and the one switch the test flips: whether the context is open.
struct seam_counts {
    int make_current = 0;
    int load_gl_functions = 0;
    int create = 0;
    int destroy = 0;
    int given_back = 0;
};

seam_counts counts;
bool context_is_open = true;

void reset_counts() { counts = seam_counts{}; }

bool nothing_was_made() {
    return counts.make_current == 0 && counts.load_gl_functions == 0 && counts.create == 0;
}

// Opens the chain display -> window -> context, then calls the facade's open() with the switch
// set as the test wants. The switch is read only by is_open(), after the chain is built.
gltfx_rslt<gltfx_renderer_2d> open_renderer(bool open_context, const gltfx_renderer_2d_desc &desc) {
    gltfx_rslt<gltfx_display> display = gltfx_display::open();
    gltfx_rslt<gltfx_window> window = gltfx_window::open(display.value(), gltfx_window_desc{});
    gltfx_rslt<gltfx_gl_context> context =
        gltfx_gl_context::open(window.value(), gltfx_gl_context_desc{});
    context_is_open = open_context;
    return gltfx_renderer_2d::open(context.value(), desc);
}

gltfx_renderer_2d_desc with_curve(double curve_max_error_pixels) {
    gltfx_renderer_2d_desc desc{};
    desc.curve_max_error_pixels = curve_max_error_pixels;
    return desc;
}

} // namespace

// The fakes of what renderer_2d_facade.cpp forwards to, and of the chain that builds its inputs.
namespace glintfx {

// The chain that builds the inputs of open(). Each one hands back a handle with a null impl.
gltfx_rslt<gltfx_display> gltfx_display::open() noexcept {
    return gltfx_rslt<gltfx_display>::ok(gltfx_display(nullptr));
}
gltfx_display::gltfx_display(gltfx_display &&other) noexcept : m_impl(other.m_impl) {}
gltfx_display &gltfx_display::operator=(gltfx_display &&other) noexcept {
    m_impl = other.m_impl;
    return *this;
}
gltfx_display::~gltfx_display() { ++counts.given_back; }

gltfx_rslt<gltfx_window> gltfx_window::open(gltfx_display &, const gltfx_window_desc &) noexcept {
    return gltfx_rslt<gltfx_window>::ok(gltfx_window(nullptr));
}
gltfx_window::gltfx_window(gltfx_window &&other) noexcept : m_impl(other.m_impl) {}
gltfx_window &gltfx_window::operator=(gltfx_window &&other) noexcept {
    m_impl = other.m_impl;
    return *this;
}
gltfx_window::~gltfx_window() { ++counts.given_back; }

gltfx_rslt<gltfx_gl_context> gltfx_gl_context::open(gltfx_window &,
                                                    const gltfx_gl_context_desc &) noexcept {
    return gltfx_rslt<gltfx_gl_context>::ok(gltfx_gl_context(nullptr));
}
gltfx_gl_context::gltfx_gl_context(gltfx_gl_context &&other) noexcept : m_impl(other.m_impl) {}
gltfx_gl_context &gltfx_gl_context::operator=(gltfx_gl_context &&other) noexcept {
    m_impl = other.m_impl;
    return *this;
}
gltfx_gl_context::~gltfx_gl_context() { ++counts.given_back; }

bool gltfx_gl_context::is_open() const noexcept { return context_is_open; }

gltfx_rslt<std::int64_t> gltfx_gl_context::option(gltfx_gfx_option) const noexcept {
    return gltfx_rslt<std::int64_t>::ok(0);
}

gl_context_impl *gl_context_internal_access::get(gltfx_gl_context &) noexcept { return nullptr; }

gltfx_rslt<void> gl_context_interior_make_current(void *) noexcept {
    ++counts.make_current;
    return gltfx_rslt<void>::ok();
}

std::pair<std::uint32_t, std::uint32_t> gl_context_interior_surface_size(const void *) noexcept {
    return {0U, 0U};
}

void *gl_context_interior_resolve(void *, const char *) noexcept { return nullptr; }

namespace render {

gltfx_rslt<gl_function_table> load_gl_functions(gl_context_proc_address_fn, void *) noexcept {
    ++counts.load_gl_functions;
    return gltfx_rslt<gl_function_table>::ok(gl_function_table{});
}

} // namespace render

namespace draw2d {

gltfx_err gl_load_refusal(const gltfx_err &loader_error) noexcept { return loader_error; }

} // namespace draw2d

// The one fake that keeps heap memory on each heap: 4096 bytes of operator new, and 1024 bytes of
// the C heap through the seam. These are the positive control of both ledgers.
gltfx_rslt<renderer_2d_impl *> renderer_2d_impl::create(const renderer_2d_host &,
                                                        const render::gl_function_table &,
                                                        const renderer_2d_options &) noexcept {
    ++counts.create;
    kept_by_create = std::make_unique<char[]>(4096);
    kept_c_block = glintfx::heap_c::reallocate(nullptr, 1024);
    return gltfx_rslt<renderer_2d_impl *>::ok(nullptr);
}

void renderer_2d_impl::destroy(renderer_2d_impl *) noexcept { ++counts.destroy; }

// The frame machine is not reached by any case here. Each member the facade forwards to is still
// defined, so that the archive does not pull the real renderer_2d_impl.o, whose create() and
// destroy() would then clash with the fakes above.
void renderer_2d_impl::begin_frame(const gltfx_frame_2d_desc &) noexcept {}
void renderer_2d_impl::begin_batch() noexcept {}
void renderer_2d_impl::begin_batch(const gltfx_transform &) noexcept {}
void renderer_2d_impl::fill_rect(const gltfx_rect_world &, gltfx_rgba, gltfx_draw_layer) noexcept {}
void renderer_2d_impl::fill_quad(const gltfx_quad_world &, gltfx_rgba, gltfx_draw_layer) noexcept {}
void renderer_2d_impl::flush() noexcept {}
gltfx_rslt<gltfx_frame_2d_report> renderer_2d_impl::finish_frame() noexcept {
    return gltfx_rslt<gltfx_frame_2d_report>::err(gltfx_err(gltfx_err_code::unsupported));
}
gltfx_frame_2d_report renderer_2d_impl::last_frame_report() const noexcept { return {}; }

} // namespace glintfx

// The positive control. A valid call reaches each of the three once, and keeps the blocks its
// create() holds on both heaps, which shows the counters and the ledgers both count: a zero in a
// refusal case means something only if this same instrument gives a one (GL-40).
GLINTFX_TEST(renderer_2d_facade_refusal_a_valid_call_reaches_each_once) {
    reset_counts();
    kept_by_create.reset();
    glintfx::heap_c::release(kept_c_block);
    kept_c_block = nullptr;
    const heap_mark before = mark_heap();
    const gltfx_rslt<gltfx_renderer_2d> made = open_renderer(true, with_curve(0.5));
    GLINTFX_CHECK(!made.has_error());
    GLINTFX_CHECK(counts.make_current == 1);
    GLINTFX_CHECK(counts.load_gl_functions == 1);
    GLINTFX_CHECK(counts.create == 1);
    GLINTFX_CHECK(live_bytes() - before.operator_new_bytes == 4096);
    GLINTFX_CHECK(c_live_bytes() - before.c_heap_bytes == 1024);
}

// A closed context is refused by name, before any GL call. The desc is valid here, so only the
// context can be the reason. Once the caller lets go of the error, both heaps hold what they held
// before the call: the error's own block belongs to the caller's result, not to the library.
GLINTFX_TEST(renderer_2d_facade_refusal_a_closed_context_is_refused_before_anything_is_made) {
    reset_counts();
    const heap_mark before = mark_heap();
    {
        const gltfx_rslt<gltfx_renderer_2d> refused = open_renderer(false, with_curve(0.25));
        GLINTFX_CHECK(refused.has_error());
        GLINTFX_CHECK(refused.err().code() == gltfx_err_code::invalid_argument);
        GLINTFX_CHECK(refused.err().rejected_value() == "context");
        GLINTFX_CHECK(nothing_was_made());
    }
    GLINTFX_CHECK(heap_is_as_marked(before));
}

// The context is checked first: with a closed context AND a NaN curve, the refusal is still the
// context, and still nothing is made and nothing is kept on either heap.
GLINTFX_TEST(renderer_2d_facade_refusal_a_closed_context_wins_over_a_nan_curve) {
    reset_counts();
    const heap_mark before = mark_heap();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    {
        const gltfx_rslt<gltfx_renderer_2d> refused = open_renderer(false, with_curve(nan));
        GLINTFX_CHECK(refused.has_error());
        GLINTFX_CHECK(refused.err().rejected_value() == "context");
        GLINTFX_CHECK(nothing_was_made());
    }
    GLINTFX_CHECK(heap_is_as_marked(before));
}

// An open context and a curve tolerance that is not a finite number above zero is refused by name,
// before any GL call, for each of the four bad values. Each refusal keeps no byte on either heap.
GLINTFX_TEST(renderer_2d_facade_refusal_a_bad_curve_is_refused_before_anything_is_made) {
    const double bad_curves[] = {
        std::numeric_limits<double>::quiet_NaN(),
        0.0,
        -1.0,
        std::numeric_limits<double>::infinity(),
    };
    for (const double curve : bad_curves) {
        reset_counts();
        const heap_mark before = mark_heap();
        {
            const gltfx_rslt<gltfx_renderer_2d> refused = open_renderer(true, with_curve(curve));
            GLINTFX_CHECK(refused.has_error());
            GLINTFX_CHECK(refused.err().code() == gltfx_err_code::invalid_argument);
            GLINTFX_CHECK(refused.err().rejected_value() == "curve_max_error_pixels");
            GLINTFX_CHECK(nothing_was_made());
        }
        GLINTFX_CHECK(heap_is_as_marked(before));
    }
}
