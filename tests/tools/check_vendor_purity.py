#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_vendor_purity.py - CI gate for GODS_LAWS.md GL-07 (dependencia
# zero) and GL-40 (piso de varredura nao-vazia).
#
# WIDENED in fatia VENDOR-SWEEP-GATE (TODO.md, onda W7-B), plan at
# /var/tmp/glintfx-plan/vendor-sweep-gate.md. The gate used to look at
# ONE hardcoded path (third_party/khronos/) and declare that in its
# own name/messages - a vendorized folder anywhere else in the tree
# had no owner at all (rc=0, silently, exactly the GODS_LAWS.md GL-40
# defect shape: "it does not look, and prints green"). This version
# alarges the SAME single question the gate always asked - "is
# anything foreign living outside the one exception the leader
# opened?" - to the whole tree, instead of adding a second gate next
# to it (GODS_LAWS.md GL-17: one question, one atom; a second gate
# would have quadruplicated the closed Khronos-path list that already
# lives in this file, check_spdx.py and AUDITORIAS.md chapter 1).
#
# THREE ENUMERATIONS, ONE VERDICT (GODS_LAWS.md GL-17: each function
# does one thing; the shape check_dep_zero.py's own a/b/c sub-checks
# already proved in this house):
#
#   E1 - the UNIVERSE, and the GODS_LAWS.md GL-40 scan floor. Union of
#        `git ls-files` (tracked) and `git ls-files --others
#        --exclude-standard` (untracked, not gitignored) - the exact
#        shape check_spdx.py's own scanned_files() already uses.
#        len(E1) == 0 reproves: a repository with nothing in it is a
#        broken scan, never "nothing to reprove, so pass".
#
#   E2 - directories of VENDOR FORM: any path segment (case-folded)
#        matching a closed vocabulary (third_party, vendor, deps,
#        submodule, sdk, ...; see VENDOR_FORM_VOCABULARY below).
#        Every file under a matched directory must be in
#        KNOWN_VENDOR_FILES, or it is a violation. GODS_LAWS.md
#        DECISAO AUTONOMA 2 (plan SS3.4): zero files found under ANY
#        vendor-form directory ALSO reproves - the Khronos exception
#        has exactly three files today, and them silently vanishing
#        is news, never normal.
#
#   E3 - THIRD-PARTY ARTIFACT FORM: a file whose own NAME identifies
#        it as vendored regardless of which directory it sits in -
#        a binary library extension (.a/.lib/.so/.dylib/.dll/.o/.obj),
#        an archived source package (.zip/.tar/.tar.gz/.tar.bz2/
#        .tar.xz/.tgz/.7z/.rar/.jar/.whl/.crate/.gem), or the exact
#        basename '.gitmodules' (a git submodule declaration).
#
# WHY E3 IS A REAL FILESYSTEM WALK, NOT "E1 filtered by extension" AS
# THE PLAN DOCUMENT (SS3.3) LITERALLY DESCRIBES - the one deliberate,
# measured deviation from that document's wording in this fatia,
# recorded here per GODS_LAWS.md GL-27 (fact separated from inference)
# and reported to the orchestrator at delivery time:
#
#   Measured against this repository's own .gitignore, section
#   "Artefatos de compilacao": *.o *.obj *.a *.lib *.so *.so.* *.dylib
#   *.dll *.exe are ALL repository-wide gitignored patterns - which is
#   EXACTLY the extension set E3 exists to catch. `git ls-files
#   --others --exclude-standard` is DEFINED to drop every path
#   .gitignore excludes (git-ls-files(1), "--exclude-standard"). A
#   design that builds E3 by filtering E1 would therefore be
#   STRUCTURALLY BLIND to a third-party .a/.o/.so/.dll/.lib planted
#   anywhere outside a vendor-form directory: the very GODS_LAWS.md
#   GL-40 defect shape ("it does not look") this whole fatia exists to
#   close, reintroduced one layer up. Measured, not assumed: this
#   file's own --selftest (selftest_negative_binary_artifact_control)
#   plants src/core/libfoo.a and requires rc=1 - the sabotage this
#   fatia's plan document names S4. Under "E3 sobre E1" that fixture
#   is invisible by construction (.a is gitignored) and the control
#   could never turn red honestly. E3 below walks the real filesystem
#   instead (os.walk, same as E2, and the same reason GATE-TREE-
#   PARITY-NEWLINE already gives: an intruder has to be caught even
#   BEFORE `git add`, and a gitignored one is the earliest case of
#   that, not an exception to it).
#
# THE ONE HARD, EXPLICIT PRUNE THAT KEEPS THIS SAFE FOR PERFORMANCE
# AND FALSE POSITIVES (GODS_LAWS.md GL-40 item 3: a prune is reported,
# never a silent hole): a directory is skipped, never descended, ONLY
# when it actually CONTAINS a CMake build marker at its own root
# (CMakeCache.txt, build.ninja or CMakeFiles/ - is_build_output_dir()
# below), and its count is printed. Measured on this exact repository,
# 21-22/09/2026: six such directories (build, build-static,
# build-preci, build-errcopy-red, build-f5-oom, build-verif-f4) hold
# thousands of files between them, and EVERY .o/.a/.so/.exe the real
# compiler writes there is the project's OWN build output, never
# distributed - without this prune, E3 would flag thousands of
# legitimate build artifacts as "third-party".
#
# THIS PRUNE USED TO MATCH BY NAME PREFIX ("build*", case-folded) -
# FIXED to presence-only after a real sabotage caught it: a directory
# only has to START WITH "build" to satisfy a prefix test, never has
# to BE a build tree. The team-lead's own review (against commit
# 016fbad, 22/09/2026) planted a third-party header, AGPL-stamped,
# under `builder/third_party/stb/` - "builder" starts with "build",
# so the prefix rule pruned it, the universe count (E1) still rose by
# one (698 instead of 697), and the verdict still said "nenhum
# intruso". Reproduced and confirmed red before this fix, same as any
# other sabotage in this file. Presence-based pruning covers every
# real build* directory this repository has (measured above) without
# guessing a name at all, and a directory this cannot even list
# (permission, race) is never pruned by assumption - fail toward
# scanning it, not toward skipping it.
#
# CONTAINMENT RULE (team-lead finding #2 against commit b7a7712, same
# night, 22/09/2026): presence-only pruning fixed the direct case but
# missed the NESTED one - `builder/third_party/stb/` with a FORGED
# `CMakeCache.txt` dropped next to the intruder file. `third_party`
# (the parent) is correctly never pruned (it matches the vocabulary),
# but `stb` (the child) matches no vocabulary word of its own, so the
# presence check alone pruned IT away, and the one file living inside
# it disappeared with it - universe count still rose (698), verdict
# still said "nenhum intruso". Fixed in scan_tree() below: no prune of
# ANY kind (vendor-form match or build-marker presence) is ever
# evaluated for a directory that is already a descendant of a matched
# vendor-form ancestor - the vocabulary match, once found, extends to
# the WHOLE subtree beneath it, unconditionally.
#
# THE FAMILY THIS FILE KEEPS ATTRACTING, NAMED SO THE NEXT REVIEWER
# LOOKS FOR IT ON SIGHT: three times in one evening (the name-prefix
# build prune, this containment gap, and see also E3-over-E1 above,
# which is the same shape one layer up) the SAME signature appeared -
# the universe count (E1) is measured HONESTLY and rises to include
# the planted file, while the VERDICT still says clean. A rising
# universe count is not proof of coverage; only the presence of the
# planted PATH in the violation list is. Any future change to this
# file's pruning or classification logic has to be checked against
# this shape specifically: plant something, confirm E1 counted it,
# THEN confirm the verdict names it - counting is not catching.
#
# WHY NOTHING ELSE IS PRUNED BY GENERIC GIT-IGNORE STATUS, ON PURPOSE:
# a vendor-form directory (E2) or a third-party artifact (E3) is never
# skipped for being gitignored, even though the plan document's SS3.3
# describes pruning "todo diretorio que git check-ignore reportar como
# ignorado". Hiding a vendored folder or a vendored binary behind a
# new .gitignore entry must not be a way past this gate - that would
# make the gate WORSE than absent (GODS_LAWS.md GL-40's own framing:
# false-green confidence is worse than a known-missing gate). This is
# flagged to the orchestrator as a finding, not silently decided.
#
# PORT LINEAGE (unchanged from the version this widens): originally
# POSIX sh (tests/tools/check_vendor_purity.sh, ubuntu-only "leis" job,
# never registered as a ctest case), ported to python3 and registered
# unguarded in tests/CMakeLists.txt (vendor_purity_test,
# vendor_purity_selftest) so it runs inside the same ctest invocation
# on all five platforms - see git history for that port's own
# GATE-TREE-PARITY-NEWLINE fix (os.walk() reads filesystem entries as
# discrete strings; a hostile filename containing a literal newline
# byte cannot desync it, unlike a newline-joined shell listing).
#
# THE CLOSED KHRONOS LIST IS STILL DUPLICATED, NOT IMPORTED, from
# check_spdx.py's own KNOWN_KHRONOS_VENDOR_FILES - unchanged by this
# fatia (VENDOR-LIST-SIBLING, a separate TODO.md item, is what ties
# the two together with check_sibling_lists.py; out of scope here). If
# this three-entry list ever changes, update BOTH this file's
# KNOWN_VENDOR_FILES and check_spdx.py's KNOWN_KHRONOS_VENDOR_FILES.
#
# Usage:
#   check_vendor_purity.py <repo-root-directory>
#   check_vendor_purity.py --selftest
#
# --selftest runs the ten controls GODS_LAWS.md GL-40, this fatia's
# plan (SS5.3) and the team-lead's own review (two rounds, 22/09/2026,
# against commits 016fbad and b7a7712) require: positive,
# negative(E2: vendor-form directory), negative(FAKE BUILD DIRECTORY:
# vendor-form nested under a directory that starts with "build" but
# holds no CMake marker - the review's FIRST sabotage), negative
# (FORGED MARKER UNDER A VENDOR-FORM ANCESTOR: a build marker planted
# two levels deep, inside an already-matched vendor-form directory -
# the review's SECOND sabotage, against the first fix), negative(E3:
# binary artifact), negative(E3: submodule marker), empty scan
# (universe, E1), empty scan (vendor exception vanished, DECISAO
# AUTONOMA 2), the ESCAPE control (widening the exception is only
# possible by editing this file's own source, never at the command
# line), and non-git (scan refusal, never presumed empty - the same
# discipline check_spdx.py's own --selftest already carries).
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import os
import shutil
import stat
import subprocess
import sys

SCRIPT_NAME = "check_vendor_purity.py"

# E2's exception list - DUPLICATED from check_spdx.py's own
# KNOWN_KHRONOS_VENDOR_FILES (see this file's header for why).
KNOWN_VENDOR_FILES = frozenset({
    "third_party/khronos/gl.xml",
    "third_party/khronos/LICENSE-APACHE-2.0.txt",
    "third_party/khronos/README.md",
})

# Declared stage roots (errata 27): directories where the container
# build stages a regenerated copy of the library. A file under one is
# accepted only when byte for byte equal to its closed-list original.
STAGE_ROOTS = ("tests/container/_arch_ports_lib",)

# E3's exceptions. Both empty/False today, MEASURED (this file's
# header, "PORT LINEAGE" section; also `git ls-files | grep -Ei
# '\.(a|so|lib|dll|dylib|o|obj|zip|tar|gz|7z)$'` and `find ... -iname
# '.gitmodules'` both return nothing against the real tree, 21/09/2026)
# - never assumed. Widening either is ONLY possible by editing this
# file's own source (the ESCAPE control below proves it), the same
# escape check_dep_zero.py's FIND_PACKAGE_ALLOWLIST already uses.
KNOWN_BINARY_ARTIFACTS = frozenset()
ALLOW_GIT_SUBMODULES = False

# E2's closed vocabulary. Matched against a WHOLE path segment,
# case-folded (GODS_LAWS.md project GL-04: same behaviour on every
# platform, including case-insensitive Windows filesystems), never a
# substring - "libs" does not match "lib", and "third_party_growth"
# (the container memory counter this repo already has, unrelated
# entirely) does not match "third_party" either.
#
# 'lib'/'libs' are DELIBERATELY left out: in a project that IS a
# library, they are common, legitimate directory names and would
# false-positive constantly. Registered here so nobody "completes" the
# list without thinking about it (this fatia's plan, SS3.3).
VENDOR_FORM_VOCABULARY = frozenset({
    "third_party", "thirdparty", "third-party",
    "3rdparty", "3rd_party", "3rd-party",
    "vendor", "vendors", "vendored",
    "external", "externals", "extern",
    "deps", "_deps", "dependencies",
    "contrib", "contribs",
    "submodule", "submodules", "subprojects",
    "imported", "bundled", "foreign", "upstream",
    "prebuilt", "prebuilts", "sdk", "sdks",
})

# E3's closed extension sets, case-folded. Checked in this order:
# multi-part archive suffixes first (".tar.gz" must not be classified
# by its final ".gz"-shaped component alone), then a single
# os.path.splitext() lookup against the two flat sets.
ARCHIVE_MULTI_SUFFIXES = (".tar.gz", ".tar.bz2", ".tar.xz")
BINARY_LIBRARY_EXTENSIONS = frozenset({
    ".a", ".lib", ".so", ".dylib", ".dll", ".o", ".obj",
})
ARCHIVE_PACKAGE_EXTENSIONS = frozenset({
    ".zip", ".tar", ".tgz", ".7z", ".rar", ".jar", ".whl", ".crate", ".gem",
})

FORM_VENDOR_DIRECTORY = "diretorio vendorizado"
FORM_BINARY_ARTIFACT = "artefato binario"
FORM_SUBMODULE = "submodulo"


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- E1: the universe, and the GODS_LAWS.md GL-40 scan floor ---------


def git_ls_files_z(root, extra_args):
    """Runs `git -C root ls-files -z <extra_args>`, decoded via the
    filesystem encoding with surrogateescape - the same tolerant,
    lossless round-trip check_spdx.py's own git_ls_files_z() already
    uses. Returns (paths, ok); ok is False when git itself refused
    (not a repository, or git missing) so the caller can turn that
    into an explicit, named refusal, never a silent empty result.
    """
    try:
        result = subprocess.run(
            ["git", "-C", root, "ls-files", "-z", *extra_args],
            capture_output=True,
        )
    except FileNotFoundError:
        return [], False
    if result.returncode != 0:
        return [], False
    raw = result.stdout
    if not raw:
        return [], True
    if raw.endswith(b"\0"):
        raw = raw[:-1]
    encoding = sys.getfilesystemencoding()
    paths = [chunk.decode(encoding, errors="surrogateescape") for chunk in raw.split(b"\0")]
    return paths, True


def scanned_repo_files(root):
    """E1: union of tracked and untracked-not-gitignored paths.
    Returns (tracked, untracked, ok).
    """
    tracked, ok = git_ls_files_z(root, [])
    if not ok:
        return [], [], False
    untracked, ok = git_ls_files_z(root, ["--others", "--exclude-standard"])
    if not ok:
        return [], [], False
    return tracked, untracked, True


# --- E2 + E3: the real filesystem walk -------------------------------


# GODS_LAWS.md GL-40 finding (team-lead sabotage against commit
# 016fbad, 22/09/2026, reproduced and confirmed red by the
# implementer before this fix): the previous version of this prune
# matched by NAME PREFIX (`name.casefold().startswith("build")`) -
# and a directory only has to START WITH "build" to satisfy that,
# never has to BE a build tree. `builder/`, `build_tools/`,
# `buildsystem/`, `src/buildings/` all match the prefix and hold no
# build output whatsoever; a third-party artifact planted under any
# of them was pruned away unseen, while the universe count (E1) still
# rose to include it - "contagem certa, universo errado", the same
# shape this project already named for the OPPOSITE defect
# (feedback_lista_vazia_degenera_o_comando). Declaring the prune in
# the success message (this file already did that) does not turn a
# blind spot into coverage.
BUILD_MARKER_ENTRIES = frozenset({"CMakeCache.txt", "build.ninja", "CMakeFiles"})


def is_build_output_dir(dir_abs_path):
    """The one hard, explicit, always-reported prune (see this file's
    header) - now by PRESENCE, never by name. A directory is pruned
    only when it actually CONTAINS a CMake build-system marker at its
    own root. Measured against every build* directory this repository
    has today (build, build-static, build-preci, build-errcopy-red,
    build-f5-oom, build-verif-f4, 21-22/09/2026): all six carry
    CMakeCache.txt, build.ninja AND CMakeFiles/ at their own root -
    presence-based pruning covers every one of them without any name
    guess at all. A directory this cannot open (permission, race) is
    never pruned by assumption - fail toward scanning it, not toward
    skipping it.
    """
    try:
        entries = set(os.listdir(dir_abs_path))
    except OSError:
        return False
    return bool(entries & BUILD_MARKER_ENTRIES)


def is_linked_worktree_of(root, dir_abs_path):
    """Prune by MARKER, never by name (L-55, infra trail): true only
    when the directory holds a `.git` FILE (not a directory) whose
    first line is `gitdir: <path>` and whose path resolves, symlinks
    followed, to an existing directory under <root>/.git/worktrees/.
    The admin dir must also point back at this very `.git` file (its
    `gitdir` file). A `.git` file pointing anywhere else, or at a real
    admin dir it does not own (forged), prunes nothing. Unreadable or malformed means not pruned: fail toward
    scanning.
    """
    marker = os.path.join(dir_abs_path, ".git")
    if not os.path.isfile(marker):
        return False
    try:
        with open(marker, "r", encoding="utf-8") as handle:
            first_line = handle.readline().strip()
    except (OSError, UnicodeDecodeError):
        return False
    prefix = "gitdir:"
    if not first_line.startswith(prefix):
        return False
    target = os.path.realpath(
        os.path.join(dir_abs_path, first_line[len(prefix):].strip())
    )
    worktrees_dir = os.path.realpath(os.path.join(root, ".git", "worktrees"))
    if not (os.path.isdir(target) and os.path.dirname(target) == worktrees_dir):
        return False
    # Back-pointer: a real worktree's admin dir records, in its own
    # `gitdir` file, the path of the `.git` file that owns it. Any
    # directory can POINT at a real admin dir, only the owner is pointed
    # back at; a mismatch or unreadable file prunes nothing.
    try:
        with open(os.path.join(target, "gitdir"), "r", encoding="utf-8") as handle:
            owner = handle.readline().strip()
    except (OSError, UnicodeDecodeError):
        return False
    return os.path.realpath(owner) == os.path.realpath(marker)


def is_vendor_form_segment(name):
    return name.casefold() in VENDOR_FORM_VOCABULARY


def artifact_form(relative_path):
    """Classifies a single path (POSIX form, relative to root) as a
    third-party artifact FORM, by name alone - content is never
    opened; that is a different question with its own dedicated gate
    (the sha256 check in src/render/CMakeLists.txt). Returns one of
    FORM_SUBMODULE / FORM_BINARY_ARTIFACT, or None.
    """
    basename = relative_path.rsplit("/", 1)[-1]
    folded = basename.casefold()
    if folded == ".gitmodules":
        return FORM_SUBMODULE
    for suffix in ARCHIVE_MULTI_SUFFIXES:
        if folded.endswith(suffix):
            return FORM_BINARY_ARTIFACT
    _stem, ext = os.path.splitext(folded)
    if ext in BINARY_LIBRARY_EXTENSIONS or ext in ARCHIVE_PACKAGE_EXTENSIONS:
        return FORM_BINARY_ARTIFACT
    return None


def _relative_posix(dirpath, root):
    rel = os.path.relpath(dirpath, root)
    return "" if rel == "." else rel.replace(os.sep, "/")


def _join_posix(rel_dir, name):
    return name if not rel_dir else f"{rel_dir}/{name}"


def _is_under_any(rel_path, ancestors):
    for ancestor in ancestors:
        if rel_path == ancestor or rel_path.startswith(ancestor + "/"):
            return True
    return False


# E2c (VENDOR-PURITY-TRABALHO, GODS_LAWS.md GL-09 do projeto, emenda de 22/10/2026): a area de
# trabalho do projeto, `.trabalho/`, e a UNICA poda por nome deste gate, e so' quando e a filha
# DIRETA da raiz e o git a confirma como ignorada (`git check-ignore -q -- .trabalho/` sai 0). Nao e
# regra de prefixo, nem de profundidade, nem de "qualquer ignorado": um .trabalho em outro lugar,
# ou um que o git nao ignora, e varrido inteiro. Qualquer outra saida do git (1, sem git, erro) e
# NAO podar: falha na direcao de varrer, como o cabecalho manda.
TRABALHO_DIR = ".trabalho"


def trabalho_ignorada(root):
    try:
        done = subprocess.run(
            ["git", "-C", root, "check-ignore", "-q", "--", TRABALHO_DIR + "/"],
            capture_output=True,
        )
    except OSError:
        return False
    return done.returncode == 0


def scan_tree(root):
    """Single os.walk pass from root, feeding BOTH E2 (vendor_files)
    and E3 (artifacts) at once - see this file's header for why E3 is
    a filesystem walk and not `git ls-files` filtered by extension.

    '.git' is never listed, never descended (not a vendor form; not
    a question this gate asks). Any directory that actually CONTAINS a
    CMake build marker (is_build_output_dir() - presence, never name)
    is pruned the same way, explicitly, and counted
    (pruned_build_dirs) - never a silent hole. Every OTHER directory
    is walked in full regardless of git-ignore status - deliberately
    (this file's header).

    A directory whose own segment matches VENDOR_FORM_VOCABULARY is
    NEVER pruned (matched or not), and every file physically under it
    - at any depth, including in a NESTED vendor-form directory - is
    E2 vendor_files. Since os.walk(topdown=True) visits a directory
    before its children, a segment discovered while processing its
    parent's dirnames is already in `vendor_dirs` by the time that
    child directory's own files are visited (_is_under_any() below).

    CONTAINMENT RULE (team-lead finding #2, 22/09/2026, this file's
    header): that "never pruned" promise is not just about the
    matched directory itself - it extends to EVERY descendant of it,
    unconditionally. `under_vendor_dir` is computed once per
    directory, from the SAME ancestor list, and consulted BEFORE any
    prune decision for that directory's own children - a build marker
    (forged or real) found inside an already-matched vendor-form
    subtree prunes nothing.

    Returns (vendor_files, artifacts, pruned_build_dirs,
    pruned_worktrees, pruned_trabalho), all POSIX-
    relative to root, all de-duplicated and sorted.
    """
    vendor_dirs = []
    pruned_build_dirs = []
    pruned_worktrees = []
    pruned_trabalho = []
    vendor_files = []
    artifacts = []

    for dirpath, dirnames, filenames in os.walk(root, topdown=True):
        rel_dirpath = _relative_posix(dirpath, root)

        # Computed BEFORE the dirnames loop below, on purpose (team-
        # lead finding #2 against commit b7a7712, 22/09/2026): the
        # containment rule has to gate the PRUNE decision for this
        # directory's own children, not just the later classification
        # of ITS files. `rel_dirpath` was already resolved by the
        # PARENT iteration (os.walk visits a directory before its
        # children), so if a vendor-form ancestor was found on the way
        # here, it is already in `vendor_dirs`.
        under_vendor_dir = _is_under_any(rel_dirpath, vendor_dirs)

        keep = []
        for name in dirnames:
            if name == ".git":
                continue
            # Vendor-form match wins over the build prune, always - a
            # directory named "vendor-build-cache" is still a vendor
            # form first (this file's own docstring for scan_tree()
            # already promises vendor-form directories are NEVER
            # pruned, and that promise has to hold before the build
            # check runs, not after).
            if is_vendor_form_segment(name):
                keep.append(name)
                vendor_dirs.append(_join_posix(rel_dirpath, name))
                continue
            # CONTAINMENT RULE (team-lead finding #2, 22/09/2026): no
            # prune of ANY kind applies below a vendor-form ancestor,
            # build marker or not. A single earlier fix (vendor-form
            # match wins over the build prune, right above) covered
            # only the DIRECT child that itself matches the
            # vocabulary - it did not descend. Reproduced: a forged
            # `CMakeCache.txt` dropped next to an intruder INSIDE an
            # already-matched vendor-form directory
            # (builder/third_party/stb/, with `stb/` itself matching
            # no vocabulary word) pruned `stb/` away by presence alone,
            # and the one file that lived there was the whole reason
            # to look - "698 caminhos varridos ... nenhum intruso",
            # the exact universe-right-verdict-wrong shape this file's
            # header already names for the sibling defect this commit
            # fixes. Once ANY ancestor of the CURRENT directory matched
            # the vocabulary, every one of ITS descendants is walked
            # in full, no exceptions, regardless of what marker sits
            # inside them.
            if under_vendor_dir:
                keep.append(name)
                continue
            if rel_dirpath == "" and name == TRABALHO_DIR and trabalho_ignorada(root):
                pruned_trabalho.append(name)
                continue
            if is_linked_worktree_of(root, os.path.join(dirpath, name)):
                pruned_worktrees.append(_join_posix(rel_dirpath, name))
                continue
            if is_build_output_dir(os.path.join(dirpath, name)):
                pruned_build_dirs.append(_join_posix(rel_dirpath, name))
                continue
            keep.append(name)
        dirnames[:] = keep

        for name in filenames:
            rel_path = _join_posix(rel_dirpath, name)
            if under_vendor_dir:
                vendor_files.append(rel_path)
            form = artifact_form(rel_path)
            if form is not None:
                artifacts.append((rel_path, form))

    return (
        sorted(set(vendor_files)),
        sorted(set(artifacts)),
        sorted(set(pruned_build_dirs)),
        sorted(set(pruned_worktrees)),
        sorted(set(pruned_trabalho)),
    )


# --- the single verdict -----------------------------------------------


def staged_copy_original(root, path):
    """Returns the closed-list path this file is an accepted staged
    copy of, or None. Accepted only when the file sits directly under
    a declared stage root, names a closed-list file there, and is byte
    for byte equal to that closed-list file in the repository. The
    exception is the content, never the path.
    """
    for stage_root in STAGE_ROOTS:
        prefix = stage_root + "/"
        if not path.startswith(prefix):
            continue
        original = path[len(prefix):]
        if original not in KNOWN_VENDOR_FILES:
            return None
        try:
            with open(os.path.join(root, path), "rb") as staged:
                staged_bytes = staged.read()
            with open(os.path.join(root, original), "rb") as source:
                source_bytes = source.read()
        except OSError:
            return None
        return original if staged_bytes == source_bytes else None
    return None


def check_vendor_purity(root):
    """Mirrors the pre-widening function's own return-code contract:
    True (pass, prints the ok summary to stdout) or False (reprove,
    prints violations to stderr) - never raises for an ordinary
    reprove.
    """
    tracked, untracked, ok = scanned_repo_files(root)
    if not ok:
        print(
            f"{SCRIPT_NAME}: 'git ls-files' falhou em '{root}' (nao e "
            "repositorio git, ou git indisponivel) - varredura recusada, "
            "nunca presumida vazia",
            file=sys.stderr,
        )
        return False

    # GATE-SYMLINK-ENUMERATION: a symbolic link to a DIRECTORY is not a file of the universe: it is
    # counted and declared here, never read. A link to a file stays in the count.
    dir_links = {
        p for p in tracked + untracked
        if os.path.islink(os.path.join(root, p)) and os.path.isdir(os.path.join(root, p))
    }
    tracked = [p for p in tracked if p not in dir_links]
    untracked = [p for p in untracked if p not in dir_links]
    universe_count = len(tracked) + len(untracked)
    if universe_count == 0:
        print(
            f"{SCRIPT_NAME}: varredura vazia (0 arquivos rastreados ou "
            "nao rastreados em toda a arvore)",
            file=sys.stderr,
        )
        return False

    vendor_files, artifacts, pruned_build_dirs, pruned_worktrees, pruned_trabalho = scan_tree(root)

    # GODS_LAWS.md DECISAO AUTONOMA 2 (plan SS3.4): zero files under
    # ANY vendor-form directory is its own, DISTINCT reprove from the
    # universe-empty case above - the Khronos exception has three
    # files today; them vanishing is news, never "nothing to look at".
    if not vendor_files:
        print(
            f"{SCRIPT_NAME}: varredura vazia sob diretorio de forma "
            "vendorizada (0 arquivo(s) encontrado(s); a excecao "
            "GODS_LAWS.md GL-07 No 1 tem tres arquivos hoje - se ela foi "
            "legitimamente fechada pelo lider, o caminho e editar "
            "KNOWN_VENDOR_FILES, nunca deixar a varredura silenciar)",
            file=sys.stderr,
        )
        return False

    violations = []
    staged_accepted = 0
    for path in vendor_files:
        if path in KNOWN_VENDOR_FILES:
            continue
        if staged_copy_original(root, path) is not None:
            staged_accepted += 1
            continue
        violations.append((path, FORM_VENDOR_DIRECTORY))
    for path, form in artifacts:
        if form == FORM_SUBMODULE and ALLOW_GIT_SUBMODULES:
            continue
        if form == FORM_BINARY_ARTIFACT and path in KNOWN_BINARY_ARTIFACTS:
            continue
        violations.append((path, form))

    if violations:
        violations = sorted(set(violations))
        print(
            f"{SCRIPT_NAME}: PROIBIDO (GODS_LAWS.md GL-07: 'a excecao nao "
            f"e transitiva'): {len(violations)} caminho(s) de terceiro "
            "fora da lista fechada de excecoes:",
            file=sys.stderr,
        )
        for path, form in violations:
            print(f"  [{form}] {path}", file=sys.stderr)
        return False

    if dir_links:
        print(f"{SCRIPT_NAME}: {len(dir_links)} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    print(
        f"{SCRIPT_NAME}: {universe_count} caminho(s) varrido(s) na arvore, "
        f"{len(vendor_files)} sob diretorio de forma vendorizada, "
        f"{len(KNOWN_VENDOR_FILES)} na lista fechada - nenhum intruso "
        f"({len(pruned_build_dirs)} diretorio(s) build*/ podado(s), "
        f"{len(pruned_worktrees)} copia(s) de trabalho ligada(s) podada(s), "
        f"{staged_accepted} copia(s) estagiada(s) aceita(s), "
        f"{len(pruned_trabalho)} area(s) de trabalho .trabalho/ podada(s) "
        "(GL-09 do projeto, ignorada pelo git))"
    )
    for podada in pruned_trabalho:
        print(f"{SCRIPT_NAME}: poda: {podada}/ (area de trabalho da GL-09 do projeto, ignorada pelo git)")
    return True


# --- real mode -----------------------------------------------------------


def real_main(args):
    if len(args) != 1:
        fail("usage: check_vendor_purity.py <repo-root-directory>")
    root = args[0]
    if not os.path.isdir(root):
        fail(f"directory not found: {root}")
    if not check_vendor_purity(root):
        fail("arquivo de terceiro fora da excecao encontrado (ver mensagem acima)")


# --- fixtures and controls for --selftest -----------------------------


def make_scratch_workdir():
    # A hand written Unix path does not exist on every platform
    # (Windows has no /tmp). os.environ.get("TMPDIR") without a
    # hardcoded fallback lets the folder fall through to
    # tempfile.gettempdir(), which already checks TMPDIR/TEMP/TMP and
    # then the platform default.
    # Imported here, on the --selftest path only: the check mode of this
    # gate still runs as a single file, and this file's own escape control
    # runs an edited copy of it from its scratch folder, where no sibling
    # module exists. The import comes before anything is created: a copy
    # without the sibling module fails here and leaves nothing in the
    # temporary folder.
    import selftest_git_fence

    return selftest_git_fence.make_fenced_scratch_dir(
        "glintfx-vendor-purity-selftest-",
        os.environ.get("TMPDIR"),
    )


def _clear_readonly_and_retry(func, path, _exc_info_or_exc):
    """shutil.rmtree() onexc/onerror callback. DUPLICATED from
    check_spdx.py's own function of the same name (see that file's
    header on the house convention of duplicating small standalone-
    script helpers instead of sharing a module) - `git init` leaves
    read-only bits on Windows that a plain rmtree cannot remove.
    """
    for target in (os.path.dirname(path), path):
        if target and os.path.exists(target):
            try:
                os.chmod(target, stat.S_IWRITE | stat.S_IREAD | stat.S_IEXEC)
            except OSError:
                pass
    func(path)


def remove_tree_tolerant(path, ignore_errors=False):
    """DUPLICATED from check_spdx.py's own function of the same name -
    see there for the full measured account (GODS_LAWS.md GL-40,
    04/09/2026)."""
    if not os.path.exists(path):
        return
    kwargs = {"onexc": _clear_readonly_and_retry} if sys.version_info >= (3, 12) else {"onerror": _clear_readonly_and_retry}
    try:
        shutil.rmtree(path, **kwargs)
    except OSError:
        if not ignore_errors:
            raise


def init_fixture_repo(root):
    """Every --selftest fixture is now a REAL git repository (E1
    needs `git ls-files` to work) - `git init` alone is enough, the
    controls never need a commit: an untracked-and-not-gitignored file
    already counts via `git ls-files --others --exclude-standard`,
    the same discipline check_spdx.py's own fixtures use.
    """
    os.makedirs(root, exist_ok=True)
    subprocess.run(["git", "-C", root, "init", "-q"], check=True)
    subprocess.run(["git", "-C", root, "config", "user.email", "selftest@check-vendor-purity.invalid"], check=True)
    subprocess.run(["git", "-C", root, "config", "user.name", "check_vendor_purity selftest"], check=True)


# Fixture content - the three files the exception named, nothing else.
# Fixture content, never the real gl.xml/LICENSE/README (does not need
# to be: this gate compares PATH, never content nor sha256 - that job
# belongs to the integrity gate in src/render/CMakeLists.txt).
def make_clean_fixture(root):
    vendor_dir = os.path.join(root, "third_party", "khronos")
    os.makedirs(vendor_dir, exist_ok=True)
    with open(os.path.join(vendor_dir, "gl.xml"), "w", encoding="utf-8") as handle:
        handle.write("<comment>fixture, nao o gl.xml real</comment>\n")
    with open(
        os.path.join(vendor_dir, "LICENSE-APACHE-2.0.txt"), "w", encoding="utf-8"
    ) as handle:
        handle.write("Apache License 2.0 full text, fixture\n")
    with open(os.path.join(vendor_dir, "README.md"), "w", encoding="utf-8") as handle:
        handle.write("# fixture, nao o README real\n")


def _make_capture():
    """Returns a `capture(fn)` helper that runs fn() with stdout AND
    stderr redirected to an in-memory buffer - same shape check_spdx.py's
    own _make_capture() already established for this house.
    """
    import contextlib
    import io

    class _Captured:
        __slots__ = ("result", "text")

        def __init__(self, result, text):
            self.result = result
            self.text = text

    def capture(fn):
        buffer = io.StringIO()
        with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
            result = fn()
        return _Captured(result, buffer.getvalue())

    return capture


# Positive control: exactly the three named files. Expected: passes,
# and prints all three GODS_LAWS.md GL-40 counts.
def selftest_positive_control(scratch, capture):
    root = os.path.join(scratch, "positive")
    init_fixture_repo(root)
    make_clean_fixture(root)

    outcome = capture(lambda: check_vendor_purity(root))
    if not outcome.result:
        print(
            "selftest: controle POSITIVO FALHOU (fixture limpa deveria ter sido aprovada)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    ok = True
    for needle in ("3 sob diretorio de forma vendorizada", "3 na lista fechada"):
        if needle not in outcome.text:
            print(
                f"selftest: controle POSITIVO FALHOU (aprovou, mas nao "
                f"imprimiu a contagem '{needle}')",
                file=sys.stderr,
            )
            ok = False
    if ok:
        print(
            "selftest: controle POSITIVO OK (exatamente os tres arquivos "
            "nomeados, nada mais, aprovado, tres contagens impressas)"
        )
    return ok


# Negative control, E2: the three legitimate files PLUS a vendor-form
# directory intruder elsewhere in the tree (src/vendor/, not
# third_party/). Expected: reproves, cites the intruder's exact path,
# names the form, never accuses any of the three legitimate ones.
def selftest_negative_vendor_dir_control(scratch, capture):
    root = os.path.join(scratch, "negative-vendor-dir")
    init_fixture_repo(root)
    make_clean_fixture(root)
    intruder_dir = os.path.join(root, "src", "vendor")
    os.makedirs(intruder_dir, exist_ok=True)
    with open(os.path.join(intruder_dir, "x.c"), "w", encoding="utf-8") as handle:
        handle.write("// SPDX-License-Identifier: AGPL-3.0-or-later\nint x;\n")

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result:
        print(
            "selftest: controle NEGATIVO(E2) FALHOU (diretorio de forma "
            "vendorizada fora de third_party/ deveria ter sido reprovado)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False

    ok = True
    if "src/vendor/x.c" not in outcome.text or FORM_VENDOR_DIRECTORY not in outcome.text:
        print(
            "selftest: controle NEGATIVO(E2) FALHOU (reprovou, mas nao "
            "citou o caminho exato ou a forma)",
            file=sys.stderr,
        )
        ok = False
    for legitimo in KNOWN_VENDOR_FILES:
        if legitimo in outcome.text:
            print(
                f"selftest: controle NEGATIVO(E2) FALHOU (acusou o "
                f"arquivo legitimo '{legitimo}')",
                file=sys.stderr,
            )
            ok = False
    if ok:
        print(
            "selftest: controle NEGATIVO(E2) OK (src/vendor/x.c citado "
            "pelo caminho exato e pela forma, os tres legitimos intactos)"
        )
    return ok


# Negative control, FAKE BUILD DIRECTORY (GODS_LAWS.md GL-40 finding,
# team-lead sabotage against commit 016fbad, 22/09/2026): the three
# legitimate files PLUS a vendor-form directory nested under a
# directory whose NAME starts with "build" but that holds no CMake
# build marker at all - `builder/third_party/stb/stb_image.h`, AGPL-
# stamped. The name-prefix prune this fatia originally shipped with
# pruned "builder/" away unseen (it starts with "build") while the
# universe count (E1) still rose to include the planted file -
# "contagem certa, universo errado". Expected: reproves, cites the
# exact nested path, names the form - `builder/` is never confused
# with a real build tree just because of its name.
def selftest_negative_fake_build_dir_control(scratch, capture):
    root = os.path.join(scratch, "negative-fake-build-dir")
    init_fixture_repo(root)
    make_clean_fixture(root)
    intruder_dir = os.path.join(root, "builder", "third_party", "stb")
    os.makedirs(intruder_dir, exist_ok=True)
    with open(os.path.join(intruder_dir, "stb_image.h"), "w", encoding="utf-8") as handle:
        handle.write("// SPDX-License-Identifier: AGPL-3.0-or-later\nint stb_decode(void);\n")

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result:
        print(
            "selftest: controle NEGATIVO(FAKE-BUILD-DIR) FALHOU "
            "(builder/third_party/stb/stb_image.h deveria ter sido "
            "reprovado - 'builder' nao e' arvore de build so' por "
            "comecar com 'build')",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False

    ok = True
    if "builder/third_party/stb/stb_image.h" not in outcome.text or FORM_VENDOR_DIRECTORY not in outcome.text:
        print(
            "selftest: controle NEGATIVO(FAKE-BUILD-DIR) FALHOU "
            "(reprovou, mas nao citou o caminho exato ou a forma)",
            file=sys.stderr,
        )
        ok = False
    for legitimo in KNOWN_VENDOR_FILES:
        if legitimo in outcome.text:
            print(
                f"selftest: controle NEGATIVO(FAKE-BUILD-DIR) FALHOU "
                f"(acusou o arquivo legitimo '{legitimo}')",
                file=sys.stderr,
            )
            ok = False
    if ok:
        print(
            "selftest: controle NEGATIVO(FAKE-BUILD-DIR) OK "
            "(builder/third_party/stb/stb_image.h citado pelo caminho "
            "exato - 'builder/' nunca podado so' por comecar com 'build')"
        )
    return ok


# Negative control, FORGED MARKER UNDER A VENDOR-FORM ANCESTOR
# (GODS_LAWS.md GL-40 finding #2, team-lead sabotage against commit
# b7a7712, 22/09/2026): the three legitimate files PLUS an intruder
# nested TWO levels under a vendor-form directory
# (builder/third_party/stb/) sharing its own immediate directory with
# a FORGED CMakeCache.txt - "stb/" itself matches no vocabulary word,
# so presence-based pruning alone (the b7a7712 fix) would still prune
# it away, taking the one file living inside it with it. Deliberately
# nothing else lives under builder/third_party/ in this fixture: if a
# sibling legitimate file existed there too, the gate would reprove
# regardless of whether the containment rule worked, and this control
# would pass by accident (exactly the shape the team-lead's own
# instructions warn about). Expected: reproves, cites the intruder's
# exact path despite the forged marker sitting right next to it.
def selftest_negative_forged_marker_under_vendor_control(scratch, capture):
    root = os.path.join(scratch, "negative-forged-marker-under-vendor")
    init_fixture_repo(root)
    make_clean_fixture(root)
    intruder_dir = os.path.join(root, "builder", "third_party", "stb")
    os.makedirs(intruder_dir, exist_ok=True)
    with open(os.path.join(intruder_dir, "stb_image.h"), "w", encoding="utf-8") as handle:
        handle.write("// SPDX-License-Identifier: AGPL-3.0-or-later\nint stb_decode(void);\n")
    with open(os.path.join(intruder_dir, "CMakeCache.txt"), "w", encoding="utf-8") as handle:
        handle.write("# fake\n")

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result:
        print(
            "selftest: controle NEGATIVO(FORGED-MARKER-UNDER-VENDOR) "
            "FALHOU (builder/third_party/stb/stb_image.h deveria ter "
            "sido reprovado mesmo com CMakeCache.txt forjado ao lado)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False

    ok = True
    if "builder/third_party/stb/stb_image.h" not in outcome.text or FORM_VENDOR_DIRECTORY not in outcome.text:
        print(
            "selftest: controle NEGATIVO(FORGED-MARKER-UNDER-VENDOR) "
            "FALHOU (reprovou, mas nao citou o caminho exato ou a forma "
            "- o marcador forjado podou o diretorio e o intruso "
            "desapareceu junto)",
            file=sys.stderr,
        )
        ok = False
    for legitimo in KNOWN_VENDOR_FILES:
        if legitimo in outcome.text:
            print(
                f"selftest: controle NEGATIVO(FORGED-MARKER-UNDER-VENDOR) "
                f"FALHOU (acusou o arquivo legitimo '{legitimo}')",
                file=sys.stderr,
            )
            ok = False
    if ok:
        print(
            "selftest: controle NEGATIVO(FORGED-MARKER-UNDER-VENDOR) OK "
            "(builder/third_party/stb/stb_image.h citado mesmo com "
            "CMakeCache.txt forjado no mesmo diretorio - nenhuma poda "
            "se aplica abaixo de um ancestral de forma vendorizada)"
        )
    return ok


# Negative control, E3-binary: the three legitimate files PLUS a
# binary library extension planted OUTSIDE any vendor-form directory
# (src/core/, an ordinary source directory). Expected: reproves,
# names the form and the exact path - and this is the control that
# would be structurally impossible under "E3 sobre E1" (see this
# file's header): .a is repository-wide gitignored.
def selftest_negative_binary_artifact_control(scratch, capture):
    root = os.path.join(scratch, "negative-binary")
    init_fixture_repo(root)
    make_clean_fixture(root)
    artifact_dir = os.path.join(root, "src", "core")
    os.makedirs(artifact_dir, exist_ok=True)
    with open(os.path.join(artifact_dir, "libfoo.a"), "wb") as handle:
        handle.write(b"0123456789")

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result:
        print(
            "selftest: controle NEGATIVO(E3-binario) FALHOU (libfoo.a "
            "deveria ter sido reprovado)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False

    ok = True
    if "src/core/libfoo.a" not in outcome.text or FORM_BINARY_ARTIFACT not in outcome.text:
        print(
            "selftest: controle NEGATIVO(E3-binario) FALHOU (reprovou, "
            "mas nao citou o caminho exato ou a forma)",
            file=sys.stderr,
        )
        ok = False
    if ok:
        print(
            "selftest: controle NEGATIVO(E3-binario) OK (src/core/libfoo.a "
            "citado pelo caminho exato e pela forma 'artefato binario')"
        )
    return ok


# Negative control, E3-submodule: the three legitimate files PLUS a
# .gitmodules declaration at the repository root. Expected: reproves,
# names the form (submodulo) and the exact path.
def selftest_negative_submodule_control(scratch, capture):
    root = os.path.join(scratch, "negative-submodule")
    init_fixture_repo(root)
    make_clean_fixture(root)
    with open(os.path.join(root, ".gitmodules"), "w", encoding="utf-8") as handle:
        handle.write(
            '[submodule "evil"]\n\tpath = evil\n\turl = https://example.invalid/evil.git\n'
        )

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result:
        print(
            "selftest: controle NEGATIVO(E3-submodulo) FALHOU "
            "(.gitmodules deveria ter sido reprovado)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False

    ok = True
    if ".gitmodules" not in outcome.text or FORM_SUBMODULE not in outcome.text:
        print(
            "selftest: controle NEGATIVO(E3-submodulo) FALHOU (reprovou, "
            "mas nao citou o caminho exato ou a forma)",
            file=sys.stderr,
        )
        ok = False
    if ok:
        print(
            "selftest: controle NEGATIVO(E3-submodulo) OK (.gitmodules "
            "citado pelo caminho exato e pela forma 'submodulo')"
        )
    return ok


# Empty-scan floor, universe (E1): a real git repository with
# literally zero files, not even the Khronos exception. Expected:
# reproves with "varredura vazia" AND the universe-specific wording -
# GODS_LAWS.md GL-40's own reason to exist, never "nothing there, pass".
def selftest_empty_universe_control(scratch, capture):
    root = os.path.join(scratch, "empty-universe")
    init_fixture_repo(root)

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result:
        print(
            "selftest: controle de VARREDURA VAZIA (universo) FALHOU "
            "(arvore sem nenhum arquivo deveria ter sido recusada)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "varredura vazia (0 arquivos rastreados ou nao rastreados em toda a arvore)" not in outcome.text:
        print(
            "selftest: controle de VARREDURA VAZIA (universo) FALHOU "
            "(recusou, mas nao com a mensagem do universo)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print(
        "selftest: controle de VARREDURA VAZIA (universo) OK "
        "(arvore git sem nenhum arquivo recusada, nunca presumida ok)"
    )
    return True


# Empty-scan floor, vendor exception vanished (DECISAO AUTONOMA 2): a
# tree with ordinary files, but no third_party/ (or any other
# vendor-form directory) at all. Expected: reproves, with a message
# DISTINCT from the universe-empty one above.
def selftest_empty_vendor_scan_control(scratch, capture):
    root = os.path.join(scratch, "empty-vendor-scan")
    init_fixture_repo(root)
    ordinary_dir = os.path.join(root, "src")
    os.makedirs(ordinary_dir, exist_ok=True)
    with open(os.path.join(ordinary_dir, "main.cpp"), "w", encoding="utf-8") as handle:
        handle.write("// SPDX-License-Identifier: AGPL-3.0-or-later\nint main() { return 0; }\n")

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result:
        print(
            "selftest: controle de VARREDURA VAZIA (excecao sumida) "
            "FALHOU (arvore sem third_party/ deveria ter sido recusada)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "varredura vazia sob diretorio de forma vendorizada" not in outcome.text:
        print(
            "selftest: controle de VARREDURA VAZIA (excecao sumida) "
            "FALHOU (recusou, mas nao com a mensagem distinta da "
            "excecao vendorizada)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "varredura vazia (0 arquivos rastreados ou nao rastreados em toda a arvore)" in outcome.text:
        print(
            "selftest: controle de VARREDURA VAZIA (excecao sumida) "
            "FALHOU (usou a mensagem do universo, as duas devem ser "
            "distintas)",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: controle de VARREDURA VAZIA (excecao sumida) OK "
        "(third_party/ ausente recusado com mensagem propria, distinta "
        "da varredura vazia do universo)"
    )
    return True


# ESCAPE control (GODS_LAWS.md GL-40 item 4 / this fatia's plan SS4.2):
# widening KNOWN_VENDOR_FILES is only possible by editing THIS FILE's
# own source - same shape check_dep_zero.py's own
# selftest_escape_via_allowlist_edit() already proved for
# FIND_PACKAGE_ALLOWLIST.
def selftest_escape_via_known_vendor_files_edit(scratch):
    root = os.path.join(scratch, "escape")
    init_fixture_repo(root)
    make_clean_fixture(root)
    intruder_dir = os.path.join(root, "third_party", "evil_lib")
    os.makedirs(intruder_dir, exist_ok=True)
    with open(os.path.join(intruder_dir, "evil.c"), "w", encoding="utf-8") as handle:
        handle.write("// SPDX-License-Identifier: AGPL-3.0-or-later\nint evil;\n")

    this_script = os.path.abspath(__file__)
    r = subprocess.run([sys.executable, this_script, root], capture_output=True)
    if r.returncode == 0:
        print(
            "selftest: ESCAPE control FAILED (third_party/evil_lib/ must "
            "be reproved BEFORE the allowlist edit)",
            file=sys.stderr,
        )
        return False

    original_text = open(this_script, "r", encoding="utf-8").read()
    needle = '"third_party/khronos/README.md",\n})'
    if needle not in original_text:
        print(
            "selftest: ESCAPE control FAILED (allowlist closing line not "
            "found - selftest itself is broken)",
            file=sys.stderr,
        )
        return False
    replacement = '"third_party/khronos/README.md",\n    "third_party/evil_lib/evil.c",\n})'
    edited_text = original_text.replace(needle, replacement)

    edited_path = os.path.join(scratch, "check_vendor_purity_edited.py")
    with open(edited_path, "w", encoding="utf-8") as handle:
        handle.write(edited_text)

    r = subprocess.run([sys.executable, edited_path, root], capture_output=True)
    if r.returncode != 0:
        print(
            "selftest: ESCAPE control FAILED (editing the allowlist is "
            "the documented escape and must pass)",
            file=sys.stderr,
        )
        print(r.stdout.decode("utf-8", "replace"), file=sys.stderr)
        print(r.stderr.decode("utf-8", "replace"), file=sys.stderr)
        return False
    print(
        "selftest: ESCAPE control OK (third_party/evil_lib/evil.c "
        "reproves; the SAME SCRIPT with that path added to "
        "KNOWN_VENDOR_FILES by editing this file's source passes - no "
        "other escape exists)"
    )
    return True


# Linked-worktree prune (L-55, infra trail, 30/09/2026). A linked git
# worktree under <root>/worktrees/ holds a FULL checkout of the repo,
# including the Khronos exception, at a path the closed list does not
# name - without the prune, creating one turns this gate red at once.
# The prune is by MARKER, like the build prune: the directory must hold
# a `.git` FILE whose `gitdir:` resolves under <root>/.git/worktrees/.
# A forged `.git` file pointing anywhere else must prune nothing.
def _commit_fixture(root):
    subprocess.run(["git", "-C", root, "add", "-A"], check=True)
    subprocess.run(["git", "-C", root, "commit", "-q", "-m", "fixture"], check=True)


# Control: a real linked worktree carrying a full copy of the vendored
# files. Expected: passes, the worktree is reported as pruned.
def selftest_linked_worktree_pruned_control(scratch, capture):
    root = os.path.join(scratch, "linked-worktree")
    init_fixture_repo(root)
    make_clean_fixture(root)
    _commit_fixture(root)
    subprocess.run(
        ["git", "-C", root, "worktree", "add", "-q", os.path.join("worktrees", "wt"), "-b", "wt"],
        check=True,
    )

    outcome = capture(lambda: check_vendor_purity(root))
    if not outcome.result:
        print(
            "selftest: controle WORKTREE-LIGADA FALHOU (a copia de trabalho "
            "ligada a este repositorio deveria ter sido podada)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "1 copia(s) de trabalho ligada(s) podada(s)" not in outcome.text:
        print(
            "selftest: controle WORKTREE-LIGADA FALHOU (aprovou, mas nao "
            "declarou a poda - poda silenciosa e' buraco)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print(
        "selftest: controle WORKTREE-LIGADA OK (copia de trabalho real "
        "podada por marcador e declarada)"
    )
    return True


# Control: a directory with a FORGED `.git` file pointing outside this
# repository, holding an intruder under a vendor form. Expected: NOT
# pruned, the intruder is cited.
def selftest_forged_worktree_marker_control(scratch, capture):
    root = os.path.join(scratch, "forged-worktree")
    init_fixture_repo(root)
    make_clean_fixture(root)
    forged = os.path.join(root, "worktrees", "forged")
    intruder_dir = os.path.join(forged, "third_party", "stb")
    os.makedirs(intruder_dir, exist_ok=True)
    with open(os.path.join(intruder_dir, "stb_image.h"), "w", encoding="utf-8") as handle:
        handle.write("int stb_decode(void);\n")
    with open(os.path.join(forged, ".git"), "w", encoding="utf-8") as handle:
        handle.write("gitdir: " + os.path.join(scratch, "elsewhere", ".git", "worktrees", "x") + "\n")

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result:
        print(
            "selftest: controle WORKTREE-FORJADA FALHOU (um .git forjado "
            "apontando para fora do repositorio podou o terceiro)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "worktrees/forged/third_party/stb/stb_image.h" not in outcome.text:
        print(
            "selftest: controle WORKTREE-FORJADA FALHOU (reprovou, mas nao "
            "citou o intruso)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print(
        "selftest: controle WORKTREE-FORJADA OK (.git forjado para fora "
        "do repositorio nao poda nada, o intruso e' citado)"
    )
    return True


# Control: a REAL worktree exists, and a non-vendor-form directory holds
# a forged `.git` file pointing at that real admin dir (so the target
# exists and sits under .git/worktrees/), with an intruder inside.
# Expected: the intruder is cited, the real worktree still pruned.
def selftest_forged_worktree_to_real_admin_control(scratch, capture):
    root = os.path.join(scratch, "forged-to-real-admin")
    init_fixture_repo(root)
    make_clean_fixture(root)
    _commit_fixture(root)
    subprocess.run(
        ["git", "-C", root, "worktree", "add", "-q", os.path.join("worktrees", "real"), "-b", "real"],
        check=True,
    )
    forged = os.path.join(root, "misc")
    intruder_dir = os.path.join(forged, "third_party", "stb")
    os.makedirs(intruder_dir, exist_ok=True)
    with open(os.path.join(intruder_dir, "stb.h"), "w", encoding="utf-8") as handle:
        handle.write("int stb_decode(void);\n")
    with open(os.path.join(forged, ".git"), "w", encoding="utf-8") as handle:
        handle.write("gitdir: " + os.path.join(root, ".git", "worktrees", "real") + "\n")

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result or "misc/third_party/stb/stb.h" not in outcome.text:
        print(
            "selftest: controle WORKTREE-FORJADA-PARA-ADMIN-REAL FALHOU (um "
            ".git forjado apontando para a administracao de uma worktree "
            "real escondeu o terceiro)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print(
        "selftest: controle WORKTREE-FORJADA-PARA-ADMIN-REAL OK (so o dono "
        "da administracao e' podado, o forjado e' varrido e o intruso citado)"
    )
    return True


# Staged-copy exception (errata 27, 30/09/2026). The container build
# stages a throwaway copy of the library under a DECLARED stage root
# (tests/container/_arch_ports_lib, regenerated, git-ignored). The
# exception is the CONTENT, never the path: a staged file is accepted
# only when it sits under a declared stage root AND is byte for byte
# equal to the closed-list original in the repository. Anything else
# there (changed byte, extra file, copy outside the declared roots)
# is cited as usual.
def _make_staged_fixture(scratch, name, stage_rel, mutate=None, extra=None):
    root = os.path.join(scratch, name)
    init_fixture_repo(root)
    make_clean_fixture(root)
    stage_dir = os.path.join(root, stage_rel, "third_party", "khronos")
    os.makedirs(stage_dir, exist_ok=True)
    for known in sorted(KNOWN_VENDOR_FILES):
        base = os.path.basename(known)
        with open(os.path.join(root, known), "rb") as src:
            data = src.read()
        if mutate and base == mutate:
            data = data + b"x"
        with open(os.path.join(stage_dir, base), "wb") as dst:
            dst.write(data)
    if extra:
        with open(os.path.join(stage_dir, extra), "w", encoding="utf-8") as handle:
            handle.write("not on the closed list\n")
    return root


def selftest_staged_copy_identical_control(scratch, capture):
    root = _make_staged_fixture(scratch, "staged-ok", STAGE_ROOTS[0])
    outcome = capture(lambda: check_vendor_purity(root))
    if not outcome.result or "3 copia(s) estagiada(s) aceita(s)" not in outcome.text:
        print(
            "selftest: controle ESTAGIO-IDENTICO FALHOU (copia byte a byte "
            "igual numa raiz declarada deveria passar e ser contada)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle ESTAGIO-IDENTICO OK (aceita e contada)")
    return True


def selftest_staged_copy_changed_byte_control(scratch, capture):
    root = _make_staged_fixture(scratch, "staged-byte", STAGE_ROOTS[0], mutate="gl.xml")
    outcome = capture(lambda: check_vendor_purity(root))
    needle = STAGE_ROOTS[0] + "/third_party/khronos/gl.xml"
    if outcome.result or needle not in outcome.text:
        print(
            "selftest: controle ESTAGIO-BYTE FALHOU (1 byte trocado deveria "
            "ser acusado)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle ESTAGIO-BYTE OK (1 byte trocado acusado)")
    return True


def selftest_staged_copy_extra_file_control(scratch, capture):
    root = _make_staged_fixture(scratch, "staged-extra", STAGE_ROOTS[0], extra="stb.h")
    outcome = capture(lambda: check_vendor_purity(root))
    needle = STAGE_ROOTS[0] + "/third_party/khronos/stb.h"
    if outcome.result or needle not in outcome.text:
        print(
            "selftest: controle ESTAGIO-EXTRA FALHOU (arquivo extra ao lado "
            "deveria ser acusado)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle ESTAGIO-EXTRA OK (arquivo extra acusado)")
    return True


def selftest_staged_copy_undeclared_root_control(scratch, capture):
    root = _make_staged_fixture(scratch, "staged-undeclared", "elsewhere/_lib")
    outcome = capture(lambda: check_vendor_purity(root))
    needle = "elsewhere/_lib/third_party/khronos/gl.xml"
    if outcome.result or needle not in outcome.text:
        print(
            "selftest: controle ESTAGIO-FORA-DA-RAIZ FALHOU (copia identica "
            "fora das raizes declaradas deveria ser acusada)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle ESTAGIO-FORA-DA-RAIZ OK (copia fora da raiz acusada)")
    return True


# Non-git control: a real directory with the clean fixture's files on
# disk, but never `git init`ed. Expected: reproves by scan refusal,
# never presumed empty - the same discipline check_spdx.py's own
# --selftest already carries.
def selftest_non_git_control(scratch, capture):
    root = os.path.join(scratch, "non-git")
    os.makedirs(root, exist_ok=True)
    make_clean_fixture(root)

    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result:
        print(
            "selftest: controle NAO-GIT FALHOU (diretorio sem .git "
            "deveria ter sido recusado, nunca presumido vazio-e-ok)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "repositorio git" not in outcome.text or "varredura recusada" not in outcome.text:
        print(
            "selftest: controle NAO-GIT FALHOU (recusou, mas nao com a "
            "mensagem de recusa de varredura)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print(
        "selftest: controle NAO-GIT OK (diretorio sem .git recusado por "
        "'varredura recusada', nunca presumido vazio)"
    )
    return True


# --- E2c (VENDOR-PURITY-TRABALHO, GL-09 do projeto, emenda de 22/10): a poda de .trabalho/ ---
# Casos 1 a 6 da ordem E2c, §3(a). A unica poda por nome e a area de trabalho da raiz, ignorada
# pelo git. Qualquer outra forma (profundidade, prefixo, nao ignorada, dentro de forma vendorizada)
# varre inteira.
def _write_fixture_file(root, rel, text="fixture, nao um arquivo real\n"):
    path = os.path.join(root, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)


def _trabalho_fixture(scratch, name, gitignore, files):
    root = os.path.join(scratch, name)
    init_fixture_repo(root)
    make_clean_fixture(root)
    if gitignore is not None:
        _write_fixture_file(root, ".gitignore", gitignore)
    for rel in files:
        _write_fixture_file(root, rel)
    return root


def selftest_trabalho_podada_positive_control(scratch, capture):
    root = _trabalho_fixture(scratch, "trabalho-ignorado", "/.trabalho/\n",
                             [".trabalho/third_party/x/LICENSE", ".trabalho/libx.a"])
    outcome = capture(lambda: check_vendor_purity(root))
    if not outcome.result or "1 area(s) de trabalho .trabalho/ podada(s)" not in outcome.text:
        print("selftest: controle TRABALHO-PODADA FALHOU (a area de trabalho ignorada deveria "
              "ser podada e declarada)", file=sys.stderr)
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle TRABALHO-PODADA OK (.trabalho/ da raiz, ignorado pelo git, podado e declarado)")
    return True


def selftest_trabalho_nao_ignorada_control(scratch, capture):
    root = _trabalho_fixture(scratch, "trabalho-nao-ignorado", None, [".trabalho/libx.a"])
    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result or "libx.a" not in outcome.text:
        print("selftest: controle TRABALHO-NAO-IGNORADA FALHOU (sem a linha no .gitignore, a "
              ".trabalho/ deveria ser varrida e reprovar citando libx.a)", file=sys.stderr)
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle TRABALHO-NAO-IGNORADA OK (.trabalho/ nao ignorada e varrida: reprova citando o arquivo)")
    return True


def selftest_trabalho_fora_da_raiz_control(scratch, capture):
    root = _trabalho_fixture(scratch, "trabalho-fora-raiz", "/.trabalho/\n", ["src/.trabalho/libx.a"])
    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result or "src/.trabalho/libx.a" not in outcome.text:
        print("selftest: controle TRABALHO-FORA-DA-RAIZ FALHOU (.trabalho/ em outra profundidade nao "
              "e podada: deveria reprovar citando src/.trabalho/libx.a)", file=sys.stderr)
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle TRABALHO-FORA-DA-RAIZ OK (.trabalho/ em outra profundidade e varrida)")
    return True


def selftest_trabalho_prefixo_control(scratch, capture):
    root = _trabalho_fixture(scratch, "trabalho-prefixo", "/.trabalho-x/\n",
                             [".trabalho-x/third_party/foo/LICENSE"])
    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result or ".trabalho-x/third_party/foo/LICENSE" not in outcome.text:
        print("selftest: controle TRABALHO-PREFIXO FALHOU (a poda nao e por prefixo: .trabalho-x/ "
              "deveria ser varrida e reprovar)", file=sys.stderr)
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle TRABALHO-PREFIXO OK (.trabalho-x/ nao e podada: nome por prefixo nao vale)")
    return True


def selftest_trabalho_contencao_control(scratch, capture):
    root = _trabalho_fixture(scratch, "trabalho-contencao", ".trabalho/\n",
                             ["third_party/foo/.trabalho/x.h"])
    outcome = capture(lambda: check_vendor_purity(root))
    if outcome.result or "third_party/foo/.trabalho/x.h" not in outcome.text:
        print("selftest: controle TRABALHO-CONTENCAO FALHOU (sob forma vendorizada nada se poda: "
              "deveria reprovar citando third_party/foo/.trabalho/x.h)", file=sys.stderr)
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle TRABALHO-CONTENCAO OK (.trabalho/ dentro de forma vendorizada e varrida)")
    return True


def selftest_trabalho_sem_checkignore_control(scratch, capture):
    """Sem o check-ignore (ele falha), a poda nao acontece: o arquivo e varrido. Monkeypatch so'
    no auxiliar que pergunta ao git, dentro deste controle."""
    root = _trabalho_fixture(scratch, "trabalho-sem-checkignore", "/.trabalho/\n", [".trabalho/libx.a"])
    original = trabalho_ignorada
    try:
        globals()["trabalho_ignorada"] = lambda _root: False
        pruned, artifacts = [], []
        _vf, artifacts, _b, _w, pruned = scan_tree(root)
    finally:
        globals()["trabalho_ignorada"] = original
    if pruned or ".trabalho/libx.a" not in [path for path, _form in artifacts]:
        print("selftest: controle TRABALHO-SEM-CHECKIGNORE FALHOU (sem a confirmacao do git, a "
              "poda devia ser recusada e o arquivo varrido)", file=sys.stderr)
        return False
    print("selftest: controle TRABALHO-SEM-CHECKIGNORE OK (sem check-ignore confirmado, nada e podado)")
    return True


# GATE-SYMLINK-ENUMERATION: a symbolic link to a DIRECTORY is not a file: it leaves the universe
# count (E1) and is declared; a link to a FILE stays in the universe. Without privilege to create a
# link the control returns None (skipped, declared); skipping both on POSIX reproves in selftest_main.
def _link_or_skip(root, rel, target_rel, is_dir):
    caminho = os.path.join(root, rel)
    os.makedirs(os.path.dirname(caminho), exist_ok=True)
    alvo = os.path.relpath(os.path.join(root, target_rel), start=os.path.dirname(caminho))
    try:
        os.symlink(alvo, caminho, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print("selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: %s)" % exc)
        return False
    return True


def selftest_symlink_dir_control(scratch, capture):
    root = os.path.join(scratch, "symlink-dir")
    init_fixture_repo(root)
    make_clean_fixture(root)
    os.makedirs(os.path.join(root, "src"), exist_ok=True)
    with open(os.path.join(root, "src", "a.cpp"), "w", encoding="utf-8") as handle:
        handle.write("int a;\n")
    if not _link_or_skip(root, "docs/zz-dlink", "src", True):
        return None
    # universe: 3 khronos + src/a.cpp = 4 files; the directory link is not one of them
    outcome = capture(lambda: check_vendor_purity(root))
    ok = outcome.result
    for needle in ("4 caminho(s) varrido(s) na arvore",
                   "1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"):
        if needle not in outcome.text:
            ok = False
            print("selftest: SYMLINK-DIR FALHOU (faltou '%s')" % needle, file=sys.stderr)
    if not ok:
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: SYMLINK-DIR OK (vinculo para diretorio fora da universe, contado e declarado; aprovado)")
    return True


def selftest_symlink_file_control(scratch, capture):
    root = os.path.join(scratch, "symlink-file")
    init_fixture_repo(root)
    make_clean_fixture(root)
    os.makedirs(os.path.join(root, "src"), exist_ok=True)
    with open(os.path.join(root, "src", "a.cpp"), "w", encoding="utf-8") as handle:
        handle.write("int a;\n")
    if not _link_or_skip(root, "docs/zz-flink", "src/a.cpp", False):
        return None
    # universe: 3 khronos + src/a.cpp + the file link = 5; a link to a file stays counted
    outcome = capture(lambda: check_vendor_purity(root))
    ok = outcome.result and "5 caminho(s) varrido(s) na arvore" in outcome.text
    if "vinculo(s) simbolico(s) para diretorio" in outcome.text:
        ok = False
    if not ok:
        print("selftest: SYMLINK-ARQUIVO FALHOU (vinculo para arquivo deveria continuar na universe)", file=sys.stderr)
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: SYMLINK-ARQUIVO OK (vinculo para arquivo continua contado na universe)")
    return True


def selftest_main():
    _selftest_entry_guard_control()
    # Nothing that can fail runs between creating the scratch folder
    # and the try whose finally removes it.
    capture = _make_capture()
    scratch = make_scratch_workdir()
    try:
        controls = [
            selftest_positive_control(scratch, capture),
            selftest_negative_vendor_dir_control(scratch, capture),
            selftest_negative_fake_build_dir_control(scratch, capture),
            selftest_negative_forged_marker_under_vendor_control(scratch, capture),
            selftest_negative_binary_artifact_control(scratch, capture),
            selftest_negative_submodule_control(scratch, capture),
            selftest_empty_universe_control(scratch, capture),
            selftest_empty_vendor_scan_control(scratch, capture),
            selftest_escape_via_known_vendor_files_edit(scratch),
            selftest_non_git_control(scratch, capture),
            selftest_linked_worktree_pruned_control(scratch, capture),
            selftest_forged_worktree_marker_control(scratch, capture),
            selftest_forged_worktree_to_real_admin_control(scratch, capture),
            selftest_staged_copy_identical_control(scratch, capture),
            selftest_staged_copy_changed_byte_control(scratch, capture),
            selftest_staged_copy_extra_file_control(scratch, capture),
            selftest_staged_copy_undeclared_root_control(scratch, capture),
            selftest_trabalho_podada_positive_control(scratch, capture),
            selftest_trabalho_nao_ignorada_control(scratch, capture),
            selftest_trabalho_fora_da_raiz_control(scratch, capture),
            selftest_trabalho_prefixo_control(scratch, capture),
            selftest_trabalho_contencao_control(scratch, capture),
            selftest_trabalho_sem_checkignore_control(scratch, capture),
            selftest_symlink_dir_control(scratch, capture),
            selftest_symlink_file_control(scratch, capture),
        ]
        pulados = sum(1 for c in controls if c is None)
        if pulados == 2 and os.name == "posix":
            print("check_vendor_purity.py --selftest: vinculos PULADOS num POSIX (reprova: sem prova do GATE-SYMLINK-ENUMERATION)", file=sys.stderr)
            sys.exit(1)
        if not all(c for c in controls if c is not None):
            print("check_vendor_purity.py --selftest: FALHOU (ver acima)", file=sys.stderr)
            sys.exit(1)
        if pulados:
            print(f"check_vendor_purity.py --selftest: controles de vinculo PULADOS (sem privilegio): {pulados} de 2, declarados")
        print(f"check_vendor_purity.py --selftest: os {len(controls) - pulados} controles OK")
    finally:
        remove_tree_tolerant(scratch, ignore_errors=True)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


# Set to True only by _selftest_entry_guard_control(), once its cases pass, as the first
# statement of the selftest entry. _check_selftest_ran() reads it after main() returns.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''

_GUARD_MESSAGE = ("check_vendor_purity.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
                  "ou o controle GUARDA DA ENTRADA não foi chamado no início do selftest)")


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest entry must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(_GUARD_MESSAGE, file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on the normal exit and on the SystemExit handler; (2) the selftest
    entry calls the control as its first statement."""
    import ast

    with open(__file__, encoding="utf-8") as own:
        tree = ast.parse(own.read())
    expected = ast.parse(_MAIN_BLOCK_SOURCE).body[0]
    same_test = [node for node in tree.body
                 if isinstance(node, ast.If) and ast.dump(node.test) == ast.dump(expected.test)]
    if len(same_test) != 1:
        return f"o __main__ tem {len(same_test)} blocos, esperado 1"
    if ast.dump(same_test[0]) != ast.dump(expected):
        return "o bloco __main__ não é o esperado: a guarda falta ou não é chamada como instrução direta em todos os ramos"
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
    if len(entries) != 1 or not entries[0].body:
        return "a entrada do selftest está ausente ou vazia"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "a entrada do selftest não chama o controle GUARDA DA ENTRADA como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases
    below, and the wiring of this file is the expected one. Exits 1 naming the control."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["check_vendor_purity.py", "--selftest"], False, 1, _GUARD_MESSAGE + "\n"),
        ("rodou", ["check_vendor_purity.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_vendor_purity.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            if failure:
                break
            globals()["_SELFTEST_RAN"] = ran
            out, err = io.StringIO(), io.StringIO()
            code = None
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                try:
                    _check_selftest_ran(argv)
                except SystemExit as exc:
                    code = exc.code
            if code != expected_code or out.getvalue() or err.getvalue() != expected_err:
                failure = f"{label}: código {code!r}, err={err.getvalue()!r}"
    finally:
        globals()["_SELFTEST_RAN"] = saved
    if failure is None and "GUARDA DA ENTRADA" not in _GUARD_MESSAGE:
        failure = "a mensagem da guarda não nomeia o controle GUARDA DA ENTRADA"
    if failure is None:
        failure = _wiring_mismatch()
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
