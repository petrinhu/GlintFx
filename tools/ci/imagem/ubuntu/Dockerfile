# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/imagem/ubuntu/Dockerfile - CI-IMAGEM-UBUNTU F1 (plano do CTO em
# .trabalho/w9b/ci-ubuntu-img/plano.md, secao 1; ordem do lider de 09/12/2026).
#
# Imagem pronta do preparo Ubuntu do CI. A construcao roda o PROPRIO
# tools/ci/env/ubuntu.sh, no caminho de instalacao de hoje (fonte unica da lista
# de pacotes: a lista nao e' repetida aqui), e grava a marca que o script le na
# rodada seguinte:
#   /etc/glintfx-ci/ubuntu-pronta.env  ONDA_STAMP, BASE, DOCKERFILE_SHA, UBUNTU_SH_SHA
#                                      e MANIFESTO_SHA (os dois ultimos: sha256 do
#                                      ubuntu.sh e do manifesto da onda, como foram COPIADOS)
#   /etc/glintfx-ci/dpkg-ubuntu.txt    a lista inteira instalada (dpkg-query)
#
# A base e fixada por digest. O sha256 deste arquivo nao cabe nele mesmo, por
# isso o workflow ci-imagem-ubuntu.yml o passa como build-arg DOCKERFILE_SHA.
#
# Build args (passados pelo workflow):
#   DOCKERFILE_SHA  sha256 deste arquivo; nunca vazio (a RUN final reprova).
#   ONDA_STAMP      o mesmo de tools/ci/wave-stamp.env; so' para o rotulo OCI.

ARG BASE=ubuntu:latest@sha256:d66b366dac61b575bee2aef07e9c26e8070096fbe84a3d4d3eb0da069b5d76db
FROM ${BASE}

ARG BASE
ARG DOCKERFILE_SHA
ARG ONDA_STAMP

LABEL org.opencontainers.image.source="https://github.com/petrinhu/GlintFx" \
      org.opencontainers.image.description="Preparo Ubuntu do CI do GlintFx, onda ${ONDA_STAMP}; pacotes do snapshot.ubuntu.com/ubuntu/${ONDA_STAMP}/" \
      glintfx.source.snapshot="https://snapshot.ubuntu.com/ubuntu/${ONDA_STAMP}/" \
      glintfx.source.list="/etc/glintfx-ci/dpkg-ubuntu.txt" \
      glintfx.source.doc="/usr/share/doc/glintfx-ci/SOURCES.md"

# Os quatro arquivos que o ubuntu.sh le, no mesmo layout relativo do checkout:
# o carimbo da onda, o manifesto e o portao que confere o manifesto.
COPY tools/ci/env/ubuntu.sh /opt/glintfx-ci/tools/ci/env/ubuntu.sh
COPY tools/ci/wave-stamp.env /opt/glintfx-ci/tools/ci/wave-stamp.env
COPY tools/ci/wave-manifest/ubuntu.txt /opt/glintfx-ci/tools/ci/wave-manifest/ubuntu.txt
COPY tests/tools/check_wave_manifest.py /opt/glintfx-ci/tests/tools/check_wave_manifest.py
# A conferencia de copyright (condicao C3 do parecer do CLO), rodada depois da lista.
COPY tools/ci/imagem/ubuntu/confere_fonte.py /opt/glintfx-ci/tools/ci/imagem/ubuntu/confere_fonte.py

# O caminho de instalacao de hoje, inteiro: retry, ca-certificates, snapshot,
# update conferido, instalacao e portao de manifesto. Se o snapshot devolver 503,
# a construcao falha alto, e nao a rodada de PR.
RUN GITHUB_ENV=/dev/null bash /opt/glintfx-ci/tools/ci/env/ubuntu.sh

# SOURCES.md: onde esta a fonte de cada pacote (snapshot da mesma data). A RUN
# final confere que ele cita a onda desta imagem.
COPY tools/ci/imagem/ubuntu/SOURCES.md /usr/share/doc/glintfx-ci/SOURCES.md

# A marca e a lista da imagem. O apt continua com os indices de
# /var/lib/apt/lists, que a guarda de conteudo da imagem pronta precisa.
RUN set -eu; \
    test -n "${DOCKERFILE_SHA}" || { echo "FALHOU: DOCKERFILE_SHA vazio (GL-40)" >&2; exit 1; }; \
    arg_onda="$ONDA_STAMP"; \
    . /opt/glintfx-ci/tools/ci/wave-stamp.env; \
    test -n "$arg_onda" && test "$arg_onda" = "$ONDA_STAMP" || { echo "FALHOU: ONDA_STAMP do argumento ($arg_onda) nao e o do wave-stamp.env (GL-40)" >&2; exit 1; }; \
    grep -q "$ONDA_STAMP" /usr/share/doc/glintfx-ci/SOURCES.md || { echo "FALHOU: SOURCES.md nao cita a onda $ONDA_STAMP (GL-40)" >&2; exit 1; }; \
    mkdir -p /etc/glintfx-ci; \
    sh_sha="$(sha256sum /opt/glintfx-ci/tools/ci/env/ubuntu.sh | cut -c1-64)"; \
    manifesto_sha="$(sha256sum /opt/glintfx-ci/tools/ci/wave-manifest/ubuntu.txt | cut -c1-64)"; \
    test -n "$sh_sha" && test -n "$manifesto_sha" || { echo "FALHOU: sha vazio do ubuntu.sh ou do manifesto (GL-40)" >&2; exit 1; }; \
    printf 'ONDA_STAMP=%s\nBASE=%s\nDOCKERFILE_SHA=%s\nUBUNTU_SH_SHA=%s\nMANIFESTO_SHA=%s\n' "$ONDA_STAMP" "$BASE" "$DOCKERFILE_SHA" "$sh_sha" "$manifesto_sha" > /etc/glintfx-ci/ubuntu-pronta.env; \
    dpkg-query -W -f='${binary:Package} ${Version}\n' | sort > /etc/glintfx-ci/dpkg-ubuntu.txt; \
    test -s /etc/glintfx-ci/dpkg-ubuntu.txt; \
    python3 /opt/glintfx-ci/tools/ci/imagem/ubuntu/confere_fonte.py copyright --lista /etc/glintfx-ci/dpkg-ubuntu.txt --raiz /; \
    rm -rf /opt/glintfx-ci
