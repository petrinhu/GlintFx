<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
# Where the source of this image comes from

This image is the Ubuntu preparation of the GlintFx continuous integration.
It carries binary packages from the Ubuntu archive. This file says where the
source code of each of those packages is, so anyone who receives the image can
get it.

## What is frozen

- **Snapshot date:** `20261127T000000Z` (UTC). The same stamp is written in the
  image at `/etc/glintfx-ci/ubuntu-pronta.env` as `ONDA_STAMP`.
- **Archive:** `https://snapshot.ubuntu.com/ubuntu/20261127T000000Z/`. The
  snapshot keeps the archive as it was on that date, so the versions listed below
  stay the same for as long as the service keeps the snapshot.
- **Suites:** `resolute`, `resolute-updates`, `resolute-security`.
- **Components:** `main` and `universe`.

## What is installed

The exact list of installed binary packages and versions, as `dpkg-query` reports
them, is in the image at `/etc/glintfx-ci/dpkg-ubuntu.txt` (one `package version`
per line). Each binary package comes from a source package. The source package
and its version are what you need to rebuild it, and they can be read from the
image itself.

## How to get the source

These commands run inside the image, or in any Ubuntu system with the same
release:

```sh
# 1. Source package and version for every installed binary package.
dpkg-query -W -f='${source:Package}=${source:Version}\n' | sort -u > sources-list.txt

# 2. A deb-src entry that points at the same frozen snapshot.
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

To get the source of one package, use the same form, for example
`apt-get source --download-only gcc-14=14.3.0-14ubuntu1`.

## What this gives a reader

- The source you download is the one the binaries were built from, because both
  come from the same frozen date and the same version is named in the list.
- The archive does not change under the reader. Ubuntu keeps the snapshot
  addressed by its timestamp, so the same command gives the same source later.
- The list in step 1 is the image's own list, not a copy kept in this repository,
  so it cannot drift from what the image really contains.

This file describes where the source is. It is not a legal opinion on whether
this offer of source is enough for any license; that review belongs to the
project's legal review.

---

# Onde esta a fonte desta imagem

Esta imagem e o preparo Ubuntu do CI do GlintFx. Ela traz pacotes binarios do
arquivo Ubuntu. Este arquivo diz onde esta o codigo-fonte de cada um deles, para
quem recebe a imagem.

- **Data travada:** `20261127T000000Z` (UTC), gravada na imagem em
  `/etc/glintfx-ci/ubuntu-pronta.env` como `ONDA_STAMP`.
- **Arquivo:** `https://snapshot.ubuntu.com/ubuntu/20261127T000000Z/`, com as suites
  `resolute`, `resolute-updates` e `resolute-security`, e os componentes `main` e
  `universe`.
- **Lista de instalados:** `/etc/glintfx-ci/dpkg-ubuntu.txt`, com cada pacote
  binario e a versao exata.
- **Como baixar a fonte:** os comandos da secao "How to get the source", acima.
  Eles usam o mesmo snapshot, entao a versao da fonte bate com a do binario.

Este arquivo descreve onde esta a fonte. Nao e parecer juridico sobre se essa
oferta basta para cada licenca; essa analise cabe a revisao juridica do projeto.
