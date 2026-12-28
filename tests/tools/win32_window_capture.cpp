// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "win32_capture_child.hpp"
#include "win32_capture_grab.hpp"
#include "win32_capture_occluder.hpp"
#include "win32_capture_text.hpp"
#include "window_capture_options.hpp"
#include "window_capture_rules.hpp"

// win32_window_capture.cpp - QA-SCREEN-CAPTURE C2b-2 (D-W8-36, D-W8-37, D-W8-40 of
// /var/tmp/cto-w8/decisao-c2b.md): the Windows capture tool. It LAUNCHES the fixture itself,
// finds the fixture's window by PID and title (counting: exactly one), reads the window's pixels
// by TWO mechanisms and writes one capture pair per mechanism, in the format the comparator
// (tests/tools/capture_vs_readback.py) already reads. Test tooling, not product code. Windows only.
//
// THIS TOOL NEVER SHOWS, HIDES, MOVES OR ACTIVATES THE FIXTURE'S WINDOW (D-W8-37). The window is
// what the library made of it; a tool that forced a show state would repair the defect it exists to
// measure. It prints `visivel=` and `iconico=` as found. The one window the tool does show is its
// OWN: with --sabotage-occlude (below) the occluder (win32_capture_occluder.cpp) is shown over the
// client area, and the fixture's window is still never touched.
//
// USAGE: win32_window_capture --title <window title> --out <directory>
//            [--present-budget-ms <n>] [--exit-budget-ms <n>] [--ready-line <text>]
//            [--sabotage-occlude] [--tap-escape]
//            -- <fixture.exe> [fixture args...]
//   the fixture's command line is passed through verbatim after `--`: the driver owns it.
//   --sabotage-occlude (D-W8-42) is the debut proof of the occlusion guard: after the window is
//   found, the tool covers the client area with a window of its OWN (win32_capture_occluder.hpp),
//   and the verdict MUST be `OCLUIDA por classe=GlintFxCaptureOccluder` (exit 14). It only ever
//   produces a rejection, and only when asked for.
//
// WHAT IT DOES, in order: launch; wait for the fixture's ready line (default
// "presented at attempt", --ready-line; 30 s); find the window; print `janelas=`, `visivel=`,
// `iconico=`; (--sabotage-occlude: cover the client area); DwmFlush twice; the readiness verdict
// `veredito:` (INVISIVEL, ICONICA, FORA DA TELA, OCLUIDA, in that order) and, ONLY if the window
// is ready, PrintWindow into <out>/printwindow/ then BitBlt into <out>/bitblt/ (a window that is
// not ready is never captured, D-W8-44); WM_CLOSE; wait for the fixture's exit (default 10 s, then
// TerminateProcess).
//
// EXIT CODE: 0 all good. 1 the FIXTURE failed (never presented, exited early or non-zero, did not
// exit after WM_CLOSE). 2 the TOOL failed (bad arguments, launch, file writing); nothing measured
// about the window ever leaves with 2. 10 to 15: one code per VERDICT, the table in
// window_capture_rules.hpp (10 janelas, 11 INVISIVEL, 12 ICONICA, 13 FORA DA TELA, 14 OCLUIDA,
// 15 CAPTURA RECUSADA), and the line `veredito:` says the same in words; the driver requires the
// two to agree (D-W8-45). When several happen the first nonzero wins.
//
// ASSUMPTION, declared: 96 DPI (the CI runner). The tool is not DPI aware, so a scaled desktop
// would shift the screen coordinates the BitBlt reads.

namespace {

using glintfx::capture_tool::child_process;
using glintfx::capture_tool::pixel_rect;
using glintfx::capture_tool::tool_options;

constexpr int k_exit_ok = 0;
constexpr int k_exit_fixture = 1;
constexpr int k_exit_tool = 2;
constexpr int k_dwm_flushes = 2;

void say(const std::string &line) {
    std::printf("win32_window_capture: %s\n", line.c_str());
    (void)std::fflush(stdout);
}

struct window_search {
    DWORD process_id = 0;
    std::wstring title;
    std::vector<HWND> found;
};

BOOL CALLBACK collect_matching_window(HWND window, LPARAM parameter) {
    // NOLINTNEXTLINE(performance-no-int-to-ptr) reason: sentinel address under test
    auto &search = *reinterpret_cast<window_search *>(parameter);
    DWORD owner = 0;
    ::GetWindowThreadProcessId(window, &owner);
    wchar_t text[256] = {};
    const int length = ::GetWindowTextW(window, text, 256);
    if (owner == search.process_id && length > 0 &&
        std::wstring(text, static_cast<std::size_t>(length)) == search.title) {
        search.found.push_back(window);
    }
    return TRUE;
}

// Every top-level window of process `process_id` whose title is exactly `title`, visible or not.
std::vector<HWND> find_windows(DWORD process_id, const std::string &title) {
    window_search search{
        .process_id = process_id, .title = glintfx::capture_tool::utf8_to_wide(title), .found = {}};
    ::EnumWindows(collect_matching_window, reinterpret_cast<LPARAM>(&search));
    return search.found;
}

// DwmFlush is resolved at run time (dwmapi.dll is never linked, so the zero-dependency gates of
// the repository see no new import and no new header): the composition engine finishes what it
// was asked to draw before the screen is read. A missing DLL or export only prints a note.
using dwm_flush_function = HRESULT(WINAPI *)();

dwm_flush_function find_dwm_flush() {
    const HMODULE dwmapi = ::LoadLibraryW(L"dwmapi.dll");
    if (dwmapi == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<dwm_flush_function>(::GetProcAddress(dwmapi, "DwmFlush"));
}

void flush_dwm() {
    dwm_flush_function dwm_flush = find_dwm_flush();
    for (int flush = 1; flush <= k_dwm_flushes; ++flush) {
        say(glintfx::capture_tool::describe_dwm_flush(
            flush, dwm_flush == nullptr ? std::nullopt : std::optional<long>(dwm_flush())));
    }
}

// The window facts the plan fixes: how many, visible or not, iconic or not. Nothing here changes
// the window.
void report_window_state(HWND window) {
    say("janelas=1 visivel=" + std::to_string(::IsWindowVisible(window) != 0 ? 1 : 0) +
        " iconico=" + std::to_string(::IsIconic(window) != 0 ? 1 : 0));
}

int refuse(const std::string &why) {
    say("RECUSADO " + why);
    return k_exit_tool;
}

// One mechanism's capture goes to its own directory, named like the relay's files.
int save_capture(const std::string &directory, const glintfx::capture_tool::captured_image &image) {
    const glintfx::capture_tool::grab_result written =
        glintfx::capture_tool::write_capture_pair(directory, image);
    if (!written.ok) {
        return refuse(written.detail);
    }
    say("capture " + directory + " " + std::to_string(image.width) + "x" +
        std::to_string(image.height));
    return k_exit_ok;
}

// The system refusing a capture of a READY window is a verdict of its own (D-W8-44), printed on the
// `veredito:` line; anything else that went wrong is the tool's own failure.
int report_failed_grab(const char *mechanism, const glintfx::capture_tool::grab_result &grabbed) {
    if (!grabbed.refused) {
        return refuse(std::string(mechanism) + ": " + grabbed.detail);
    }
    const glintfx::capture_tool::verdict refusal =
        glintfx::capture_tool::judge_capture_refused(mechanism, grabbed.error);
    say("veredito: " + refusal.text);
    return refusal.code;
}

int capture_with_printwindow(HWND window, const tool_options &options) {
    glintfx::capture_tool::captured_image image;
    const glintfx::capture_tool::grab_result grabbed =
        glintfx::capture_tool::grab_with_printwindow(window, image);
    if (!grabbed.ok) {
        return report_failed_grab("printwindow", grabbed);
    }
    return save_capture(options.out_directory + "/printwindow", image);
}

// The screen read, taken only after the readiness verdict passed.
int capture_with_bitblt(const pixel_rect &client, const tool_options &options) {
    glintfx::capture_tool::captured_image image;
    const glintfx::capture_tool::grab_result grabbed =
        glintfx::capture_tool::grab_with_bitblt(client, image);
    if (!grabbed.ok) {
        return report_failed_grab("bitblt", grabbed);
    }
    return save_capture(options.out_directory + "/bitblt", image);
}

glintfx::capture_tool::window_facts read_window_facts(HWND window) {
    return {.visible = ::IsWindowVisible(window) != 0, .iconic = ::IsIconic(window) != 0};
}

// The readiness verdict (D-W8-43: INVISIVEL, ICONICA, FORA DA TELA, OCLUIDA, in that order), on its
// own line so the cause is read from the log and never inferred from `visivel=`.
glintfx::capture_tool::verdict judge_readiness(HWND window, const pixel_rect &client) {
    const glintfx::capture_tool::verdict readiness = glintfx::capture_tool::judge_capture_readiness(
        read_window_facts(window), client, glintfx::capture_tool::virtual_screen_rect(),
        glintfx::capture_tool::probe_occlusion(window, client));
    say("veredito: " + readiness.text);
    return readiness;
}

// From the unique window to the captures. The readiness (INVISIVEL, ICONICA, FORA DA TELA, OCLUIDA)
// is decided WHOLE first, and a window that is not ready never reaches PrintWindow or BitBlt
// (D-W8-44; the PrintWindow reading of a never-shown window is deliberately not measured). A
// ready window whose capture the system refuses is the verdict CAPTURA RECUSADA. All of these are
// CAPTURE verdicts (exit 10 to 15, one per verdict), never the tool's own failure (exit 2).
int capture_window(HWND window, const tool_options &options) {
    report_window_state(window);
    const pixel_rect client = glintfx::capture_tool::client_rect_on_screen(window);
    glintfx::capture_tool::window_occluder cover; // alive until the captures are done
    if (options.sabotage_occlude) {
        if (!cover.cover(client)) {
            return refuse("--sabotage-occlude: the covering window could not be shown");
        }
        say("sabotagem occlude: a janela " + std::string(glintfx::capture_tool::k_occluder_class) +
            " cobre a area cliente");
    }
    flush_dwm();
    const glintfx::capture_tool::verdict readiness = judge_readiness(window, client);
    const glintfx::capture_tool::capture_plan plan =
        glintfx::capture_tool::plan_captures(readiness);
    if (!plan.printwindow || !plan.bitblt) {
        say("nenhuma captura tentada, o veredito foi " + readiness.text);
        return readiness.code;
    }
    const int printed = capture_with_printwindow(window, options);
    if (printed != k_exit_ok) {
        return printed;
    }
    return capture_with_bitblt(client, options);
}

// The capture phase: finds THE window of the fixture and captures it. `window` stays null when the
// window was not found, so the shutdown knows whether WM_CLOSE has anyone to talk to.
int run_capture_phase(const child_process &child, const tool_options &options, HWND &window) {
    const std::vector<HWND> windows = find_windows(child.id, options.title);
    const glintfx::capture_tool::verdict unique =
        glintfx::capture_tool::judge_window_count(windows.size());
    if (!unique.pass) {
        say("veredito: " + unique.text);
        return unique.code;
    }
    window = windows.front();
    return capture_window(window, options);
}

// WM_CLOSE (when there is a window), then the fixture must exit by itself within the budget.
// `presented` tells whether the fixture's "presented" line arrived: with it false the window was
// never looked for, and the overstay sentence says that instead of "not found". PostMessageW's
// answer is READ, so the sentence claims a WM_CLOSE only when one was really posted (I-3).
int shut_down_fixture(const child_process &child, HWND window, bool presented, int exit_budget_ms) {
    using glintfx::capture_tool::close_attempt;
    close_attempt attempt =
        presented ? close_attempt::window_not_identified : close_attempt::fixture_not_presented;
    if (window != nullptr) {
        attempt = ::PostMessageW(window, WM_CLOSE, 0, 0) != 0 ? close_attempt::close_posted
                                                              : close_attempt::close_not_delivered;
    }
    unsigned long exit_code = 1;
    if (!glintfx::capture_tool::wait_for_exit(child, exit_budget_ms, exit_code)) {
        glintfx::capture_tool::terminate_child(child);
        say(glintfx::capture_tool::describe_fixture_overstay(attempt, exit_budget_ms));
        return k_exit_fixture;
    }
    say("fixture exit=" + std::to_string(exit_code));
    return exit_code == 0 ? k_exit_ok : k_exit_fixture;
}

// One Escape press and release as scan code 0x01 (KEY_ESC), in one SendInput call: the system
// queues both at once. The result is not read: a press the system refused leaves the fixture
// running, and the run fails on its exit.
void send_escape_press() {
    INPUT inputs[2] = {};
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wScan = 0x01;
    inputs[0].ki.dwFlags = KEYEVENTF_SCANCODE;
    inputs[1] = inputs[0];
    inputs[1].ki.dwFlags = KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP;
    static_cast<void>(::SendInput(2, inputs, sizeof(INPUT)));
}

// APP-EXAMPLES L4b (--tap-escape): the window is brought to the front, then one Escape press a
// second until the fixture exits or the budget runs out. A press that lands before the focus is
// lost, and the next one is sent. Unlike WM_CLOSE, the press reaches the fixture's own on_event;
// whether the fixture quit by it is judged by the driver, from the line it prints. Proven only by
// the Windows CI run of loading_screen_escape: no local run exists for it.
void tap_escape_until_exit(const child_process &child, HWND window, int budget_ms) {
    static_cast<void>(::SetForegroundWindow(window));
    const ULONGLONG deadline = ::GetTickCount64() + static_cast<ULONGLONG>(budget_ms);
    unsigned long exit_code = 0;
    while (::GetTickCount64() < deadline) {
        if (glintfx::capture_tool::wait_for_exit(child, 1000, exit_code)) {
            return;
        }
        send_escape_press();
    }
}

int run(const tool_options &options) {
    child_process child;
    if (!glintfx::capture_tool::launch_child(options.fixture_command, child)) {
        return k_exit_tool;
    }
    std::string output;
    const glintfx::capture_tool::wait_outcome waited = glintfx::capture_tool::wait_for_output(
        child, options.ready_line, options.present_budget_ms, output);
    int code = k_exit_ok;
    HWND window = nullptr;
    if (waited == glintfx::capture_tool::wait_outcome::found) {
        code = run_capture_phase(child, options, window);
    } else {
        say(waited == glintfx::capture_tool::wait_outcome::child_exited
                ? "FIXTURE saiu antes de apresentar o primeiro quadro"
                : "FIXTURE nao apresentou o primeiro quadro no orcamento");
        code = k_exit_fixture;
    }
    if (options.tap_escape && window != nullptr) {
        tap_escape_until_exit(child, window, options.exit_budget_ms);
    }
    const int shutdown_code =
        shut_down_fixture(child, window, waited == glintfx::capture_tool::wait_outcome::found,
                          options.exit_budget_ms);
    glintfx::capture_tool::close_child(child);
    return code != k_exit_ok ? code : shutdown_code;
}

} // namespace

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
int main(int argc, char **argv) {
    (void)std::setvbuf(stdout, nullptr, _IONBF, 0);
    const std::vector<std::string> args(argv + 1, argv + argc);
    tool_options options;
    if (!glintfx::capture_tool::parse_tool_options(args, options)) {
        (void)std::fprintf(stderr,
                           "usage: win32_window_capture --title <title> --out <directory> "
                           "[--present-budget-ms <n>] [--exit-budget-ms <n>] [--ready-line <text>] "
                           "[--sabotage-occlude] [--tap-escape] -- <fixture.exe> [args...]\n");
        return k_exit_tool;
    }
    const int code = run(options);
    say("exit=" + std::to_string(code));
    return code;
}
