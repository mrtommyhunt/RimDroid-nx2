# SPDX-License-Identifier: GPL-3.0-or-later
# Explicit alternate distribution: official release packages matching v011.
# Toolchain base unchanged from the successful v012 AOT stage; no pacman DB access.
FROM devkitpro/devkita64:20260219
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends curl ca-certificates zstd glslang-tools
COPY sdk_release_fallback.sh /tmp/sdk_release_fallback.sh
RUN bash /tmp/sdk_release_fallback.sh
