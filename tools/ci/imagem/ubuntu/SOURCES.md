<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
# Source code of this image

This image is the Ubuntu preparation of the GlintFx continuous integration. It
carries binary packages from the Ubuntu archive, and it is distributed by the
GlintFx project. This file says where the source code of those packages is, and
how to get a written offer for it.

## Which file applies to which image

This file is the one built into the image, at `/usr/share/doc/glintfx-ci/SOURCES.md`.
It applies to the image whose digest you pulled, and to every image built from the
same commit of the GlintFx repository. The image also carries its labels
`glintfx.source.snapshot`, `glintfx.source.list` and `glintfx.source.doc`, which
name the snapshot, the package list and this file for that build.

## Written offer of source (GPLv2 section 3(b), LGPL-2.1)

For each package in this image that is licensed under the GPL or the LGPL, the
GlintFx project offers to give you the complete corresponding source code:

- **Who offers it:** the GlintFx project, at `https://github.com/petrinhu/GlintFx`.
  Ask by opening an issue in that repository.
- **For how long:** for at least three years from the last time each version of
  this image was published, and for as long as the image is available to download.
- **Cost:** at most the cost of physically making and sending the copy.
- **What you receive:** the source of the exact package versions listed in
  `/etc/glintfx-ci/dpkg-ubuntu.txt`, even if the Ubuntu snapshot described below
  is no longer available. The project publishes that copy as the container image
  `ghcr.io/petrinhu/glintfx-ci-ubuntu-fontes`, tag `sha256-<digest>`, where
  `<digest>` is the hexadecimal part of the digest of the image you pulled, and
  keeps it for the period above.

[ADVOGADO] This offer has not yet had a review by a human lawyer. Do not treat it
as final until that review is done.

## Where the source is, and how to fetch it yourself

The source is also on the Ubuntu archive, frozen at one date:

- **Snapshot date:** `20261127T000000Z` (UTC), written in the image as `ONDA_STAMP`
  in `/etc/glintfx-ci/ubuntu-pronta.env`.
- **Archive:** `https://snapshot.ubuntu.com/ubuntu/20261127T000000Z/`.
- **Suites:** `resolute`, `resolute-updates`, `resolute-security`.
- **Components:** `main` and `universe`.

The snapshot service is run by Canonical, and this project does not control how
long a snapshot stays online. That is why the written offer above, and not the
snapshot, is what the project commits to.

Packages that come from the base image (`ubuntu:latest` pinned by digest in the
Dockerfile) and the `ca-certificates` set are installed from the live archive on
the day of the build, and may not be in the snapshot above. Their source is covered
by the written offer and the project's source copy (see above), not by the snapshot.

The exact list of installed binary packages and versions is in the image at
`/etc/glintfx-ci/dpkg-ubuntu.txt`, one `package version` per line. Each package's
license text is in `/usr/share/doc/<package>/copyright`; the build checks that
this file exists for every package in the list.

The commands below run inside the image, or on any Ubuntu system with the same
release. They need the `dpkg-dev` package to unpack the source, because
`--download-only` only downloads it.

```sh
# 1. Source package and version for every installed binary package.
dpkg-query -W -f='${source:Package}=${source:Version}\n' | sort -u > sources-list.txt

# 2. A deb-src entry that points at the snapshot above. Needs root, to write in /etc/apt.
cat > /etc/apt/sources.list.d/glintfx-snapshot-src.sources <<'SRC'
Types: deb-src
URIs: https://snapshot.ubuntu.com/ubuntu/20261127T000000Z/
Suites: resolute resolute-updates resolute-security
Components: main universe
SRC

# 3. Refresh the index and download each source package, at its exact version.
apt-get update
while read -r pacote; do
    apt-get source --download-only "$pacote"
done < sources-list.txt
```

To fetch one package, use the same form, for example
`apt-get source --download-only gcc-14=14.3.0-14ubuntu1`. The version in that example
belongs to this wave. It changes in the next wave, and the list in step 1 always
shows the version that is really installed.

## What this gives a reader

- The source you receive is the source of the binaries in this image, because both
  come from the same package versions listed in `dpkg-ubuntu.txt`.
- The offer above lasts for the stated period, and it does not depend on the
  snapshot staying online.

This file describes where the source is and what the project offers. It is not a
legal opinion on whether this offer is enough for every license. That review
belongs to a human lawyer, and it is marked [ADVOGADO] above.

---

# Codigo-fonte desta imagem

Esta imagem e o preparo Ubuntu do CI do GlintFx. Ela traz pacotes binarios do
arquivo Ubuntu e e distribuida pelo projeto GlintFx. Este arquivo diz onde esta o
codigo-fonte desses pacotes e como pedir a oferta escrita.

- **Oferta escrita:** para cada pacote GPL ou LGPL, o projeto oferece o codigo-fonte
  completo da versao exata listada em `/etc/glintfx-ci/dpkg-ubuntu.txt`. Peca abrindo
  uma issue em `https://github.com/petrinhu/GlintFx`. O prazo e de pelo menos tres
  anos a partir da ultima publicacao de cada versao da imagem. O custo e, no maximo, o
  custo de fazer e enviar a copia.
- **Arquivo Ubuntu:** o snapshot de `20261127T000000Z`, com as suites `resolute`,
  `resolute-updates` e `resolute-security`. A Canonical opera esse servico, e o
  projeto nao controla por quanto tempo ele fica no ar; por isso a oferta acima, e
  nao o snapshot, e o compromisso do projeto.
- **Pacotes da base e ca-certificates:** vieram do arquivo vivo no dia do build, e
  podem nao estar no snapshot. Sua fonte e coberta pela oferta escrita.
- **Licencas:** o texto de cada pacote esta em `/usr/share/doc/<pacote>/copyright`.

Este arquivo nao e parecer juridico. A revisao humana da oferta e pendente, e esta
marcada como [ADVOGADO] acima.
