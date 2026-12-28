// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

#include "gl_registry_codegen/loader_codegen.hpp"
#include "gl_registry_codegen/registry_parser.hpp"
#include "gl_registry_codegen/sha256.hpp"

// main.cpp - GL-LOADER (TODO.md, GODS_LAWS.md GL-07 EXCECAO No 1, GL-40).
//
// CLI entry point of the build-time gl_registry_codegen tool
// (src/render/CMakeLists.txt is the only caller). Every function below
// is one atom (GODS_LAWS.md GL-17): read the input, resolve the
// registry, render the two files, write them only if changed, verify
// integrity when asked. main() itself is the composition, not the
// logic.
//
// Usage:
//   gl_registry_codegen <gl.xml path> <output dir> [max-version]
//                        [--expect-sha256=<hex>]
//
// max-version defaults to 3.3 (GODS_LAWS.md GL-31/ESCOPO.md SS6: OpenGL
// 3.3 core is the only target this project's shipped loader ever
// generates for) - present as an optional positional argument so
// tests/gl_registry_codegen_cli_test.cpp's fixtures can exercise a
// SMALL, self-contained registry instead of the real 2.7 MB file.
//
// --expect-sha256 is OPTIONAL, deliberately: the real build
// (src/render/CMakeLists.txt) always passes it, pinned to the value
// recorded in third_party/khronos/README.md (GODS_LAWS.md GL-07 EXCECAO
// No 1, obligation 3 - the permanent proof the vendored file is still
// byte-for-byte verbatim); a test fixture never does, because a
// fixture's whole point is to NOT be the real file, and forcing every
// fixture to also carry a matching hash would couple every test in
// this suite to one literal string that has nothing to do with what
// each test is actually proving.

namespace {

void fail(std::string_view message) {
    (void)std::fprintf(stderr, "gl_registry_codegen: %s\n", std::string(message).c_str());
    std::exit(1);
}

std::string read_file_or_fail(const std::filesystem::path &path) {
    const std::ifstream file(path, std::ios::binary);
    if (!file) {
        fail("nao foi possivel abrir '" + path.string() + "' para leitura");
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// Writes `content` to `path` only if it differs from what is already
// there (or the file does not exist yet) - preserves the OUTPUT file's
// mtime across an unchanged run, so CMake's own dependency tracking
// does not trigger a needless downstream rebuild every time this tool
// runs but gl.xml itself has not changed.
void write_file_if_changed(const std::filesystem::path &path, const std::string &content) {
    if (std::filesystem::exists(path)) {
        const std::string existing = read_file_or_fail(path);
        if (existing == content) {
            return;
        }
    }
    std::filesystem::create_directories(path.parent_path());
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        fail("nao foi possivel escrever '" + path.string() + "'");
    }
    file << content;
}

// Parses "--expect-sha256=<hex>" out of argv, or returns an empty
// string when the flag is absent (see the file header comment for why
// absence is a normal, supported case, not an error).
std::string parse_expect_sha256_flag(int argc, const char *const *argv) {
    constexpr std::string_view prefix = "--expect-sha256=";
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg.starts_with(prefix)) {
            return std::string(arg.substr(prefix.size()));
        }
    }
    return {};
}

double parse_max_version_argument(int argc, const char *const *argv) {
    // Positional argument 3 (argv[3]), only when present AND not
    // itself a --flag (so "gl_registry_codegen a.xml out --expect-
    // sha256=X" without a max-version still resolves the default,
    // instead of trying to parse a flag as a version number).
    if (argc < 4) {
        return 3.3;
    }
    const std::string_view third = argv[3];
    if (third.starts_with("--")) {
        return 3.3;
    }
    // CODEGEN-NUMCONV: used to be std::stod(std::string(third)) here,
    // which THROWS std::invalid_argument straight past main() on a
    // malformed argument - an uncaught exception, std::terminate(),
    // SIGABRT, and a message ("terminate called after throwing an
    // instance of 'std::invalid_argument'  what():  stod") that never
    // even names the bad text the caller typed. parse_decimal_number()
    // is the ONE ingestion-boundary numeric parser this tool has
    // (registry_parser.hpp's own comment, shared with gl.xml's own
    // <feature number="..."> attribute) - it throws too, but main()
    // below catches it and turns it into this tool's own fail(), the
    // same clean, named, exit(1) diagnostic every OTHER invalid-input
    // path in this file already uses.
    return glintfx::gl_codegen::parse_decimal_number(third, "argumento max-version");
}

// GL-CODEGEN-HOST-TOOL (D-11 of docs/plano-fecho-w7b.md): the ABI
// handshake a cross build's configure step calls BEFORE trusting a
// host-provided binary (loader_codegen.hpp's own header comment has
// the full rationale and the double-key literal this compares
// against, elsewhere, in cmake/GlintfxGlCodegenHostTool.cmake).
// Deliberately its OWN early return in main(), ahead of the `argc < 3`
// usage check below: this flag takes NO other argument (no gl.xml
// path, no output dir - the whole point is a configure-time probe
// that needs neither), so requiring argc >= 3 first would make
// `gl_registry_codegen --codegen-abi` alone fail the usage check
// instead of ever reaching this branch.
bool handle_codegen_abi_flag(int argc, const char *const *argv) {
    if (argc != 2 || std::string_view(argv[1]) != "--codegen-abi") {
        return false;
    }
    (void)std::printf("%d\n", glintfx::gl_codegen::codegen_abi_version);
    return true;
}

} // namespace

// NOLINTNEXTLINE(misc-const-correctness) reason: the standard fixes the type of main's argv
int main(int argc, char **argv) {
    if (handle_codegen_abi_flag(argc, argv)) {
        return 0;
    }

    if (argc < 3) {
        fail("uso: gl_registry_codegen <gl.xml> <output-dir> [max-version] [--expect-sha256=<hex>] "
             "| gl_registry_codegen --codegen-abi");
    }

    // GODS_LAWS.md GL-22 ("nenhuma exceção cruza a API pública") applied
    // to this tool's own public boundary: its CLI, i.e. main() itself.
    // Everything this try wraps is free to throw internally
    // (parse_max_version_argument()'s own parse_decimal_number() call,
    // and build_gl_registry()'s own <feature number="..."> parsing,
    // CODEGEN-NUMCONV) - the ONE catch clause below is what turns that
    // into this tool's own named, clean, exit(1) diagnostic instead of
    // an unhandled std::terminate()/SIGABRT with no useful message.
    try {
        const std::filesystem::path input_path = argv[1];
        const std::filesystem::path output_dir = argv[2];
        const double max_version = parse_max_version_argument(argc, argv);
        const std::string expect_sha256 = parse_expect_sha256_flag(argc, argv);

        const std::string xml_content = read_file_or_fail(input_path);

        if (!expect_sha256.empty()) {
            const std::string actual_sha256 = glintfx::gl_codegen::sha256_hex(xml_content);
            if (actual_sha256 != expect_sha256) {
                fail("integridade do arquivo vendorizado falhou: '" + input_path.string() +
                     "' tem sha256 " + actual_sha256 + ", esperado " + expect_sha256 +
                     " (GODS_LAWS.md GL-07 EXCECAO No 1, obrigacao 3 - o arquivo deve permanecer "
                     "verbatim; "
                     "atualize third_party/khronos/README.md APENAS se o lider autorizou "
                     "re-vendorizar)");
            }
        }

        const std::vector<glintfx::gl_codegen::gl_command> commands =
            glintfx::gl_codegen::build_gl_registry(xml_content, max_version);

        // GODS_LAWS.md GL-40: zero functions generated is a FAILURE,
        // never a silent success - the exact defect class this law
        // exists to forbid (a gate that scans nothing and prints
        // green).
        if (commands.empty()) {
            fail("varredura vazia: '" + input_path.string() +
                 "' nao resolveu NENHUMA funcao GL <= " + std::to_string(max_version) +
                 " core - GODS_LAWS.md GL-40 reprova, nunca declara sucesso silencioso");
        }

        const std::filesystem::path header_path = output_dir / "gl_functions.hpp";
        const std::filesystem::path source_path = output_dir / "gl_functions.cpp";

        write_file_if_changed(header_path, glintfx::gl_codegen::render_header(commands));
        write_file_if_changed(source_path, glintfx::gl_codegen::render_source(
                                               commands, header_path.filename().string()));

        (void)std::printf(
            "gl_registry_codegen: gerou %zu funcoes GL <= %.1f core (varredura nao-vazia)\n",
            commands.size(), max_version);
    } catch (const std::exception &e) {
        fail(e.what());
    }

    return 0;
}
