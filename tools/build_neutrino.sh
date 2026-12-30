#!/bin/bash
# Build NULD's Neutrino (github.com/danielnuld/nuld-neutrino at FORK_REF) into dist/neutrino/, whole, and its
# udpfs_server.py into dist/. It is built with ps2max's LLVM, so it runs in ps2max's image, as release.yml does:
#   docker run --rm -v "$PWD:/nuld" -w /nuld ghcr.io/ps2max32/ps2max:llvm-c8583461439e sh tools/build_neutrino.sh
# FORK=<path or URL>: another copy of the fork.
set -e
FORK="${FORK:-https://github.com/danielnuld/nuld-neutrino.git}"
FORK_REF=7ab7cf8794169619f2b81269ed153e408ce88687
SCRIPTS=84cd8c2be80db657f75f9203585f8f844ce478da # ps2max32/docker
REPO="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${WORK:-/tmp/nuld-neutrino}"
rm -rf "$WORK" && git clone -q "$FORK" "$WORK" && cd "$WORK"
git checkout -q "$FORK_REF" && git submodule update -q --init
wget -qO /tmp/fetch-deps "https://raw.githubusercontent.com/ps2max32/docker/$SCRIPTS/scripts/fetch-deps.sh"
SELF_DIR="$WORK" sh /tmp/fetch-deps ps2max.deps
make -j"$(nproc)" OUT="$WORK/out" all && make OUT="$WORK/out" copy
D="$REPO/dist/neutrino"
rm -rf "$D" && mkdir -p "$D"
cp out/neutrino_unpacked.elf "$D/neutrino.elf" # the packed one hides the option names the launcher looks for
cp -r ee/loader/version.txt ee/loader/modules ee/loader/config "$D/"
rm -f "$D"/config/pcsx2* "$D"/config/ee_core.map
cp LICENSE "$D/"
cp pc/udpfs_server.py "$REPO/dist/"
