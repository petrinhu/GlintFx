<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
# Source code of this image

This image is the Arch Linux preparation of the GlintFx continuous integration. It
carries binary packages from the Arch Linux archive, and it is distributed by the
GlintFx project. This file says where the source code of those packages is, and
how to get a written offer for it.

## Which file applies to which image

This file is the one built into the image, at `/usr/share/doc/glintfx-ci/SOURCES.md`.
It applies to the image whose digest you pulled, and to every image built from the
same commit of the GlintFx repository. The image also carries its labels
`glintfx.source.snapshot`, `glintfx.source.list` and `glintfx.source.doc`.

## Written offer of source (GPLv2 section 3(b), GPLv3 section 6(b), LGPL)

For each package in this image that is licensed under the GPL or the LGPL, the
GlintFx project offers to give you the complete corresponding source code:

- **Who offers it:** the GlintFx project, at `https://github.com/petrinhu/GlintFx`.
  Ask by opening an issue in that repository.
- **For how long:** for at least three years from the last time each version of
  this image was published, and for as long as the image is available to download.
- **Cost:** at most the cost of physically making and sending the copy.
- **What you receive:** the source of the exact package versions listed in
  `/etc/glintfx-ci/pacman-arch.txt`, with the pkgbase map in
  `/etc/glintfx-ci/pkgbase-arch.txt`, even if the Arch archive described below is no
  longer available. The project keeps a private copy of that source for the period above.

[ADVOGADO] This offer has not yet had a review by a human lawyer. Do not treat it
as final until that review is done.

## Where the source is, and how to fetch it yourself

- **Archive date:** `2026/11/27`, from the wave stamp `20261127T000000Z`.
- **Archive:** `https://archive.archlinux.org/repos/2026/11/27/`.
- **Packaging:** `https://gitlab.archlinux.org/archlinux/packaging/packages/<pkgbase>`,
  tag `<pkgver>-<pkgrel>` (the tag of the exact version in the image).
- **Base image:** `archlinux` pinned by digest in the Dockerfile. Its packages are
  listed in the same `/etc/glintfx-ci/pacman-arch.txt`, and their source is covered
  by the written offer above.

The exact list of installed packages and versions is in the image at
`/etc/glintfx-ci/pacman-arch.txt`, one `name version` per line.

## Packages whose exact source was not obtained

Measured on 26/12/2026 with `resolve_fontes.py`, in a clean run over the 158 pkgbases
of the 178 packages of the image: 148 pkgbases have their source downloaded and
checked against the sha256 or b2 of the PKGBUILD (196 files, and the git sources of
84 entries recorded by URL and commit). The PGP signatures of the upstream files were
not checked (`--skippgpcheck`; the checksum still was). Ten pkgbases have no exact
source yet:

| pkgbase | version | why | licence (upstream) | status |
|---|---|---|---|---|
| gdbm | 1.26-2 | makepkg aborted ("Aborting..."), cause not investigated | GPL-3.0-or-later | GPL: blocks the publication |
| iptables | 1:1.8.13-1 | tag `1.8.13-1` not found in the packaging repository | GPL-2.0-or-later | GPL: blocks the publication |
| lm_sensors | 1:3.6.2-1 | tag `3.6.2-1` not found | LGPL-2.1-or-later / GPL-2.0-or-later | LGPL/GPL: blocks the publication |
| nftables | 1:1.1.7-3 | tag `1.1.7-3` not found | GPL-2.0-or-later | GPL: blocks the publication |
| cmake | 4.5.1-1 | makepkg aborted ("Aborting..."), cause not investigated | BSD-3-Clause | open |
| nss | 3.134-1 | makepkg aborted ("Aborting..."), cause not investigated | MPL-2.0 | open |
| lz4 | 1:1.11.1-1 | tag `1.11.1-1` not found | BSD-2-Clause | open |
| mesa | 1:26.3.1-3 | tag `26.3.1-3` not found | MIT | open |
| spirv-tools | 1:1.4.363.0-1 | tag `1.4.363.0-1` not found | Apache-2.0 | open |
| zlib | 1:1.4-1 | tag `1.4-1` not found (the packaging tags are 1.2.8-7 and older) | Zlib | open |

The licence column is the upstream licence named by the packaging convention; it is
not a legal reading, and the CLO review decides it ([ADVOGADO]). The `libglvnd`
checksum failure of the first runs did not repeat in the last clean run; it is not
in this table.

**Rule applied (GL-40 and the leader's order of 26/12/2026):** a GPL or LGPL package
without an obtainable exact source stops the publication. Four of the ten are GPL or
LGPL (gdbm, iptables, lm_sensors, nftables), so the image is not published until they
are fixed, by the leader's decision or by a new source. The pkgbase `llvm` (for
`llvm-libs`) and the git source of `gcc` (fixed commit, recorded with its URL) are
covered and are not in this list.
