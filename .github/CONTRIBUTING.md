# Contributing to glintfx

Issues and pull requests are welcome. Please treat everyone with respect.

- **Bug:** open a [bug report](https://github.com/petrinhu/GlintFx/issues/new?template=bug_report.yml).
- **Security problem:** do not open an issue. Follow the [security policy](https://github.com/petrinhu/GlintFx/security/policy).
- **Question:** ask in [Discussions](https://github.com/petrinhu/GlintFx/discussions/categories/q-a).
- **Bug fix, missing test or better documentation:** send a pull request.
- **New feature, or a change of the public API:** open a [feature request](https://github.com/petrinhu/GlintFx/issues/new?template=feature_request.yml) before you write code. The maintainer decides what is in scope.

## What the project refuses

- **A new dependency.** glintfx uses only the C++23 standard library and the
  API of the operating system. A test framework and source code copied into the
  repository are dependencies too.
- **X11**, also in tests and tools. On Linux, glintfx supports Wayland only.
- **Code copied from another project**, even when its license allows it. You may
  read other projects to learn. Check the license first, and name the project
  and its license in the commit message.
- **A file of the Steamworks SDK**, or any other file from Valve. The repository
  does not contain the SDK. To build with it, get it from Valve.
- **An exception that leaves the public API.** A public function that can fail
  returns [`gltfx_rslt<T>`](/docs/api-conventions.md).
- **Behavior that is different on Linux and on Windows.**
- **A new version number.** The maintainer makes the releases.

## Build, test and format

Install the [requirements](/README.md#building-from-source-and-running-the-tests)
first. The same section explains what to do on Windows. You also need Python 3,
`pkg-config` (on Linux) and PowerShell 7, the program `pwsh` (on Windows). Then
run these commands from the root of the repository:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

On Ubuntu, add `-DCMAKE_CXX_COMPILER=g++-14 -DCMAKE_C_COMPILER=gcc-14` to the
first command, as CI does there: CMake does not look for a compiler named
`g++-14` on its own.

To build a mode by name instead, use the presets in `CMakePresets.json`:
`cmake --preset release-shared`, `release-static`, `debug` or `release-werror`,
then `cmake --build build-<name>`.

CI builds every pull request with compiler warnings turned into errors, and
runs the tests.

Before you commit, run `clang-format -i <file>` on each C++ file that you
changed.

## Write the change

- **Test:** a change of behavior needs a test that fails without it and runs on
  Linux and on Windows. Use [`tests/crc32_test.cpp`](/tests/crc32_test.cpp) as a
  model. Then add `glintfx_add_test(<name>)` to `tests/CMakeLists.txt`, where
  `<name>` is your file without `.cpp`. If the test needs a window, say so in
  the pull request.
- **Code:** names and comments are in English, and names use `snake_case`. A
  function in `include/` or `src/` has at most 40 lines, 4 parameters and 3
  levels of nesting.
- **License line:** a new source file, script or YAML file has
  `SPDX-License-Identifier: AGPL-3.0-or-later` in its first three lines.
- **Documentation:** use plain English, without the em dash (U+2014).
- **Commit:** put one subject in each commit. The title follows
  [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/), as in
  `fix(pkgconfig): refuse a repeated field`. The text explains, in plain English,
  what was wrong or missing, what you changed and why.

## Open the pull request

Open it against `main` and fill in the template. If users of glintfx will
notice the change, add a line under `[Unreleased]` in
[`CHANGELOG.md`](/CHANGELOG.md).

**A pull request can be merged only when its closing CI run is green: Fedora and
CachyOS in full, and Windows compiling.** A maintainer starts that run with the
label `ci-completo`. Before that, CI runs only what your change needs, and your
first run waits for the approval of a maintainer. The full Windows, Ubuntu and
Arch runs happen on `main`, after the merge.

If a check blocks you, ask in the pull request. Some messages are in Portuguese
and name a rule of [`GODS_LAWS.md`](/GODS_LAWS.md) (also in Portuguese). The
project does not promise a response time.

By sending a change, you agree to publish it under
[AGPL-3.0-or-later](/LICENSE), the license of glintfx, with the
[additional permission for the Steamworks SDK](/STEAMWORKS-EXCEPTION.md).

---

Last reviewed: 2026-12-24. Owner: the glintfx maintainers.
