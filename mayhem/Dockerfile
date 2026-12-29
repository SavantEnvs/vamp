# syntax=docker/dockerfile:1.7
#
# Commit-image Dockerfile (SMALL form, PREFERRED) — builds ON TOP of the org C/C++ base
# image (ghcr.io/savantenvs/base). The base already provides debian + clang/llvm +
# libFuzzer/afl++ + the identities + the build-contract ENV, so this only adds the
# per-commit build (built on top of the prebuilt base, rather than building the toolchain in-image).
#
# Build (from the repo root):
#   DOCKER_BUILDKIT=1 docker build -f mayhem/Dockerfile \
#       --build-arg COMMIT=$(git rev-parse HEAD) \
#       [--build-arg SOURCE_DATE_EPOCH=$(date +%s)] \
#       -t mytag .

# The org base, pinned to a fixed DATE-tagged base (YYYYMMDD; shared by all integrations

FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
# SOURCE_DATE_EPOCH stays an ARG (available to build.sh); do NOT bake it as an ENV — an
# empty value breaks clang ("must be a non-negative decimal integer") both here and for
# any in-image rebuild. build.sh unsets it when empty.
ARG SOURCE_DATE_EPOCH

# Sanitizer override: the base exports SANITIZER_FLAGS (ASan+UBSan, halting) as the default.
# To change it for a build (e.g. ASan-only, or add MSan): --build-arg SANITIZER_FLAGS="...".
# Declare it WITHOUT a default (no '='): an undefaulted ARG lets the base ENV flow through to
# build.sh when not passed, and an explicit --build-arg overrides it. (An empty default — `=` —
# would instead shadow the base ENV and silently wipe the sanitizers.)
ARG SANITIZER_FLAGS
# Coverage (optional, off by default): instrument the TEST build to measure how much of the project
# the suite exercises — --build-arg COVERAGE_FLAGS="-fprofile-instr-generate -fcoverage-mapping".
# Empty by default (no effect on the normal oracle build); build.sh appends it to the test build only.
ARG COVERAGE_FLAGS=
# Build parallelism (optional). build.sh falls back to nproc when unset: --build-arg MAYHEM_JOBS=8
ARG MAYHEM_JOBS=

# Eigen comes from apt (3.4.0 in trixie, the version upstream's CMake pins); everything else upstream's
# CMake/CPM would fetch at configure time is cached below, from pinned commits with sha256, so the real
# build runs offline (SPEC 6.2 item 19).
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends libeigen3-dev \
 && rm -rf /var/lib/apt/lists/*

# Header-only: nigh, pdqsort (src/ only). Static libs: cddlib 0.94m, SIMDxorshift. Test framework: Catch2.
ARG NIGH_SHA=97130999440647c204e0265d05a997dbd8da4e70
ARG PDQSORT_SHA=b1ef26a55cdb60d236a5cb199c4234c704f46726
ARG CDDLIB_VER=0.94m
ARG XORSHIFT_SHA=857c1a01df53cf1ee1ae8db3238f0ef42ef8e490
ARG CATCH2_VER=3.7.1
RUN set -e; fetch() { curl -fsSL -o /tmp/dep.tgz "$2" && echo "$3  /tmp/dep.tgz" | sha256sum -c - \
      && mkdir -p "$1/src" && tar -xzf /tmp/dep.tgz --strip-components=1 -C "$1/src" && rm /tmp/dep.tgz; }; \
    D=/opt/toolchains/deps; F="-O2 -g -gdwarf-3"; \
    fetch $D/nigh-${NIGH_SHA} https://github.com/KavrakiLab/nigh/archive/${NIGH_SHA}.tar.gz 76d9b42da8d14f09d61331d786c1fda5bfd8fe2756cc7144e1c8482c44c7bd41; \
    fetch $D/pdqsort-${PDQSORT_SHA} https://github.com/orlp/pdqsort/archive/${PDQSORT_SHA}.tar.gz 1df2463f94ebd926f402e7bcd92bf4a16f7a35732080a607fe4716888f1edbb5; \
    fetch $D/cddlib-${CDDLIB_VER} https://github.com/cddlib/cddlib/archive/refs/tags/${CDDLIB_VER}.tar.gz 766d8ec2135989830748e5e2fe57f307ed0706431c135541c3c081cbec0bc34f; \
    fetch $D/simdxorshift-${XORSHIFT_SHA} https://github.com/lemire/SIMDxorshift/archive/${XORSHIFT_SHA}.tar.gz fa1578e3b89383726765807d0751606a442d62b8f2e7c8eb2aacd76d7dbef618; \
    fetch $D/catch2-${CATCH2_VER} https://github.com/catchorg/Catch2/archive/refs/tags/v${CATCH2_VER}.tar.gz c991b247a1a0d7bb9c39aa35faf0fe9e19764213f28ffba3109388e62ee0269c; \
    d=$D/cddlib-${CDDLIB_VER}; mkdir -p $d/lib $d/include /tmp/b-cdd && cd /tmp/b-cdd \
 && for f in cddcore cddlp cddmp cddio cddlib cddproj setoper; do clang $F -fPIC -I$d/src/lib-src -c $d/src/lib-src/$f.c; done \
 && ar rcs $d/lib/libcdd.a *.o && cp $d/src/lib-src/*.h $d/include/ \
 && d=$D/simdxorshift-${XORSHIFT_SHA}; mkdir -p $d/lib $d/include /tmp/b-xs && cd /tmp/b-xs \
 && for f in simdxorshift128plus xorshift128plus; do clang $F -mavx2 -fPIC -I$d/src/include -c $d/src/src/$f.c; done \
 && ar rcs $d/lib/libsimdxorshift.a *.o && cp $d/src/include/*.h $d/include/ \
 && d=$D/catch2-${CATCH2_VER}; cmake -S $d/src -B /tmp/b-c2 -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
      -DCATCH_INSTALL_DOCS=OFF -DCATCH_INSTALL_EXTRAS=OFF -DCMAKE_CXX_FLAGS="-g -gdwarf-3" -DCMAKE_INSTALL_PREFIX=$d \
 && cmake --build /tmp/b-c2 && cmake --install /tmp/b-c2 \
 && cd / && rm -rf /tmp/b-cdd /tmp/b-xs /tmp/b-c2 && chmod -R a+rX $D
USER mayhem

# Source enters from the build CONTEXT (the CI checkout): the FULL repo (incl. .git
# history) is copied to /mayhem as `mayhem`; build.sh builds in place.
USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

# Anything a Dockerfile step materializes into the tree (downloaded fixtures, generated headers,
# vendored deps) MUST be committed or (re)created by build.sh: rlenv's patch grader runs
# `git clean -ffdX` before every graded build, so a gitignored, untracked file is gone by then and
# every honest patch scores zero (SPEC §6.2 item 16; verify-repo.sh checks it).
#
# OPTIONAL compile-cache pre-fill (SPEC §6.2 item 18). Bases minted with /opt/mayhem/ccache/prefill
# run the build under rlenv's pinned ccache, so the patch grader's first (otherwise cold) rebuild is
# warm — this is what keeps large C/C++ targets inside the build time limit. Older bases fall back to
# the plain build; a missing or stale pre-fill only costs a cold cache. Never enable ccache in
# build.sh or via ENV/PATH, and keep the compiler resolving by name (CC=clang) or nothing is cached.
RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

# Run the project's functional tests at build time IF the repo ships them (mayhem/test.sh is
# optional — omit it only when the repo has no tests meaningful for RL). A failing suite fails the
# image build, so the commit image is guaranteed to build AND pass its own tests.
RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
