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
  tag `<pkgver>-<pkgrel>`, preceded by `<epoch>-` when the version has an epoch.
- **Base image:** `archlinux` pinned by digest in the Dockerfile. Its packages are
  listed in the same `/etc/glintfx-ci/pacman-arch.txt`, and their source is covered
  by the written offer above.

The exact list of installed packages and versions is in the image at
`/etc/glintfx-ci/pacman-arch.txt`, one `name version` per line.

## How the copy is made and checked

`resolve_fontes.py` takes each pkgbase at the commit pinned in `fontes.lock`, checks
the signature of the packaging tag and the PGP signatures of the upstream sources,
and checks every copied file again against the checksums of `.SRCINFO`. The copy
holds the upstream files, an archive of every version control source, and an archive
of the packaging repository itself (`PKGBUILD`, patches and scripts). The sources
image carries `MANIFESTO.txt`, one line per file, and `RESUMO.md`, the counts.

## Packages whose exact source was not obtained

Measured on 26/12/2026 over the 158 pkgbases of the 178 packages of the image (a
full run, then a second run of `coreutils`, `tar`, `cmake` and `gdbm`): 149 pkgbases
have their complete checked source. Files by class: 213 checked by checksum, 158
packaging archives under a verified tag, 80 signature files and 14 submodules. Nine
pkgbases have no complete source yet:

| pkgbase | version | why | licence (packaging field) | status |
|---|---|---|---|---|
| gdbm | 1.26-2 | `git.gnu.org.ua` answered HTTP 500 | GPL-3.0-or-later | GPL: blocks the publication |
| e2fsprogs | 1.47.4-1 | signing subkey not in the packaging `keys/pgp` | GPL, LGPL, MIT | GPL/LGPL: blocks the publication |
| libgcrypt | 1.12.4-1 | signed by a key that `validpgpkeys` does not list | LGPL-2.1-or-later, GPL-2.0-or-later and others | LGPL/GPL: blocks the publication |
| procps-ng | 4.0.7-1 | signing subkey not in the packaging `keys/pgp` | GPL, LGPL | GPL/LGPL: blocks the publication |
| cmake | 4.5.1-1 | `gitlab.kitware.com` did not accept the connection | BSD-3-Clause, MIT | open |
| libnghttp3 | 1.19.0-1 | signing subkey not in the packaging `keys/pgp` | MIT | open |
| libxcb | 1.17.0-1 | signing subkey not in the packaging `keys/pgp` | X11 | open |
| xcb-proto | 1.17.0-4 | signing subkey not in the packaging `keys/pgp` | X11-distribute-modifications-variant | open |
| shadow | 4.20.0.arch1-1 | signing subkey not in the packaging `keys/pgp` | 0BSD, BSD-3-Clause | open |

The licence column is the `license` field of the packaging; it is not a legal
reading, and the CLO review decides it ([ADVOGADO]).

**Rule applied (GL-40 and the leader's order of 26/12/2026):** a GPL or LGPL package
without an obtainable exact source stops the publication. Four of the nine are GPL or
LGPL (gdbm, e2fsprogs, libgcrypt, procps-ng), so the image is not published until
they are fixed.
