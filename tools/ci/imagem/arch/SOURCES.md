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

(The source is also published next to the image: see "Where the source is".)

- **Who offers it:** the GlintFx project, at `https://github.com/petrinhu/GlintFx`.
  Ask by opening an issue in that repository.
- **For how long:** for at least three years from the last time each version of
  this image was published, and for as long as the image is available to download.
- **Cost:** at most the cost of physically making and sending the copy.
- **What you receive:** the source of the exact package versions listed in
  `/etc/glintfx-ci/pacman-arch.txt`, with the pkgbase map in
  `/etc/glintfx-ci/pkgbase-arch.txt`, even if the Arch archive described below is no
  longer available. The project keeps that copy in its container registry for the
  period above.

[ADVOGADO] This offer has not yet had a review by a human lawyer. Do not treat it
as final until that review is done.

## Where the source is, and how to fetch it yourself

**The source copy of this image** is published by the project as the container image
`ghcr.io/petrinhu/glintfx-ci-arch-fontes`, tag `sha256-<digest>`, where `<digest>` is
the hexadecimal part of the digest of the image you pulled
(`ghcr.io/petrinhu/glintfx-ci-arch@sha256:<digest>`):

    docker pull ghcr.io/petrinhu/glintfx-ci-arch-fontes:sha256-<digest>

The files are under `/fontes/` in that image, with `MANIFESTO.txt` and `RESUMO.md`.

**The same source upstream:**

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
the signature of the packaging tag with the Arch keyring, asks `makepkg` to check the
upstream PGP signatures, and checks every copied file again against the checksums of
`.SRCINFO`. The copy holds the upstream files, an archive of every version control
source, and an archive of the packaging repository itself (`PKGBUILD`, patches and
scripts). The sources image carries `MANIFESTO.txt`, one line per file, and
`RESUMO.md`, the counts.

**When the upstream PGP signature does not verify** (a key or subkey that the
packaging repository does not ship), the source is accepted only if the signed
`PKGBUILD` fixes its content with a strong checksum, and `RESUMO.md` names the
package. A source without that checksum is rejected.

**Official second address:** if the download fails, `cmake` is fetched from
`github.com/Kitware/CMake`, `gdbm` from `git.savannah.gnu.org` and `gmp` from
`ftp.gnu.org`. `coreutils` and `gnulib` are fetched from the mirrors
their maintainers keep at `github.com/coreutils`. The checksum of
the signed `PKGBUILD` is the same for both addresses (for `gnulib`, the commit that
the checked main source names).

**Second address outside the project of the package:** if `thrysoee.dk` fails, `libedit`
is fetched from `deb.debian.org` (Debian's `orig` tarball, the same file under another
name). It is accepted only if it matches the checksum of the signed `PKGBUILD`. Approved
by the leader on 28/12/2026. Debian's pool keeps only the versions it currently ships, so
after a version change this address may answer nothing; the copy then fails, it never
accepts another file.

**Archives that GitLab builds on request** (`/-/archive/`) have been served for the same
tag with another name for the top folder. When the file misses the signed checksum, only
that folder name is changed back, and the file is accepted only if it then matches the
signed checksum exactly. `MANIFESTO.txt` marks each such file.

## Packages whose exact source was not obtained

None. Measured on 26/12/2026 over the 158 pkgbases of the 178 packages of the image
(a full run, then runs over the ones that had failed): all 158 have their complete
checked source. Seven of them were accepted by checksum without the upstream PGP:
`e2fsprogs`, `libgcrypt`, `libnghttp3`, `libxcb`, `procps-ng`, `shadow` and
`xcb-proto`.

A package without a complete source stops the publication (`--conferir`).

## Licence texts that the image does not ship

`confere_fonte.py licencas` accepts two named gaps: `libassuan` (FSFULLR) and
`licenses` (LicenseRef-None). The licence column of the packaging is not a legal
reading, and the CLO review decides it ([ADVOGADO]).

The Arch package `e2fsprogs` ships no licence notice. The image adds it at
`/usr/share/licenses/e2fsprogs/NOTICE`, taken from the e2fsprogs source.
