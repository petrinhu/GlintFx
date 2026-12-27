# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/imagem/arch/Dockerfile - CI-IMAGEM-ARCH (ordem do lider de 26/12/2026,
# "Publicar ja"; "Igual ao ubuntu!"). Excecao NOMEADA a GL-04 e a GL-32 so' para
# esta imagem, e revogacao da D-WP1-0014 (republicar pacote do Arch), registradas
# em GODS_LAWS.md e em docs/decisions/decisoes-autonomas-2026-12.md.
#
# Imagem pronta do preparo Arch do CI. A construcao roda o PROPRIO
# tools/ci/env/arch.sh, no caminho de instalacao de hoje (fonte unica da lista:
# a linha de instalacao nao e' repetida aqui), e grava a marca que o script le:
#   /etc/glintfx-ci/arch-pronta.env   ONDA_STAMP, BASE, DOCKERFILE_SHA, ARCH_SH_SHA,
#                                     MANIFESTO_SHA
#   /etc/glintfx-ci/pacman-arch.txt   a lista inteira instalada (pacman -Q)
#   /etc/glintfx-ci/pkgbase-arch.txt  pacote -> pkgbase (de %BASE%), para achar a fonte
#
# A base e fixada por digest (a mesma do ci.yml). O sha256 deste arquivo nao cabe
# nele mesmo; o workflow ci-imagem-arch.yml o passa como build-arg DOCKERFILE_SHA.
#
# Build args (passados pelo workflow):
#   DOCKERFILE_SHA  sha256 deste arquivo; nunca vazio (a RUN final reprova).
#   ONDA_STAMP      o mesmo de tools/ci/wave-stamp.env; so' para o rotulo OCI.

ARG BASE=archlinux:latest@sha256:d4594bb2300cba11f41c2f27923eb56f63d9988909c402f9c95517d1e362c899
FROM ${BASE}

ARG BASE
ARG DOCKERFILE_SHA
ARG ONDA_STAMP

LABEL org.opencontainers.image.source="https://github.com/petrinhu/GlintFx" \
      org.opencontainers.image.description="Preparo Arch do CI do GlintFx, onda ${ONDA_STAMP}; pacotes do archive.archlinux.org/repos/ datado da onda" \
      glintfx.source.snapshot="https://archive.archlinux.org/repos/" \
      glintfx.source.list="/etc/glintfx-ci/pacman-arch.txt" \
      glintfx.source.doc="/usr/share/doc/glintfx-ci/SOURCES.md"

# Os arquivos que o arch.sh le, no mesmo layout relativo do checkout: o carimbo
# da onda, o manifesto e o portao que confere o manifesto.
COPY tools/ci/env/arch.sh /opt/glintfx-ci/tools/ci/env/arch.sh
COPY tools/ci/wave-stamp.env /opt/glintfx-ci/tools/ci/wave-stamp.env
COPY tools/ci/wave-manifest/arch.txt /opt/glintfx-ci/tools/ci/wave-manifest/arch.txt
COPY tests/tools/check_wave_manifest.py /opt/glintfx-ci/tests/tools/check_wave_manifest.py
COPY tools/ci/imagem/arch/confere_fonte.py /opt/glintfx-ci/tools/ci/imagem/arch/confere_fonte.py

# O caminho de instalacao de hoje, inteiro: retry, mirror datado, banco, instalacao
# e portao de manifesto.
RUN GITHUB_ENV=/dev/null bash /opt/glintfx-ci/tools/ci/env/arch.sh

# SOURCES.md: onde esta a fonte de cada pacote. A RUN final confere que ele cita a onda.
COPY tools/ci/imagem/arch/SOURCES.md /usr/share/doc/glintfx-ci/SOURCES.md

# Aviso de licenca que o pacote do Arch nao traz (lib/et e lib/ss, MIT). O portao
# `licencas` abaixo exige o arquivo.
COPY tools/ci/imagem/arch/e2fsprogs-NOTICE.md /usr/share/licenses/e2fsprogs/NOTICE

# A marca e as listas da imagem. A lista e' a do pacman (nome e versao exatos) e o
# mapa para o pkgbase, que e' a unidade do PKGBUILD no repositorio de empacotamento.
RUN set -eu; \
    test -n "${DOCKERFILE_SHA}" || { echo "FALHOU: DOCKERFILE_SHA vazio (GL-40)" >&2; exit 1; }; \
    arg_onda="$ONDA_STAMP"; \
    . /opt/glintfx-ci/tools/ci/wave-stamp.env; \
    test -n "$arg_onda" && test "$arg_onda" = "$ONDA_STAMP" || { echo "FALHOU: ONDA_STAMP do argumento ($arg_onda) nao e o do wave-stamp.env (GL-40)" >&2; exit 1; }; \
    grep -q "$ONDA_STAMP" /usr/share/doc/glintfx-ci/SOURCES.md || { echo "FALHOU: SOURCES.md nao cita a onda $ONDA_STAMP (GL-40)" >&2; exit 1; }; \
    mkdir -p /etc/glintfx-ci; \
    sh_sha="$(sha256sum /opt/glintfx-ci/tools/ci/env/arch.sh | cut -c1-64)"; \
    manifesto_sha="$(sha256sum /opt/glintfx-ci/tools/ci/wave-manifest/arch.txt | cut -c1-64)"; \
    test -n "$sh_sha" && test -n "$manifesto_sha" || { echo "FALHOU: sha vazio do arch.sh ou do manifesto (GL-40)" >&2; exit 1; }; \
    printf 'ONDA_STAMP=%s\nBASE=%s\nDOCKERFILE_SHA=%s\nARCH_SH_SHA=%s\nMANIFESTO_SHA=%s\n' "$ONDA_STAMP" "$BASE" "$DOCKERFILE_SHA" "$sh_sha" "$manifesto_sha" > /etc/glintfx-ci/arch-pronta.env; \
    pacman -Q | sort > /etc/glintfx-ci/pacman-arch.txt; \
    test -s /etc/glintfx-ci/pacman-arch.txt; \
    python3 /opt/glintfx-ci/tools/ci/imagem/arch/confere_fonte.py pkgbase --lista /etc/glintfx-ci/pacman-arch.txt --saida /etc/glintfx-ci/pkgbase-arch.txt; \
    python3 /opt/glintfx-ci/tools/ci/imagem/arch/confere_fonte.py licencas --lista /etc/glintfx-ci/pacman-arch.txt --raiz /; \
    rm -rf /opt/glintfx-ci
