#!/bin/bash
# Builds the Linux release tar of the port (docs/PORT.md §0.10): tomba2, tomba2-view, tomba2-unpack, tomba2-launcher, README.txt, licences.
# No game data goes into it (the game reads the player's disc image).
#   bash tools/port_linux_package.sh OUT.tar.gz DIR
# DIR: the artifact tomba2-linux of .github/workflows/launcher-exe.yml (tomba2-launcher; tomba2-view with SDL2 inside, both
# built on Ubuntu 22.04 so that older systems run them).  tomba2 itself needs no library (static i386), it is built here
# after the matching build.  The tar is a build product: never commit it.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=$(realpath -m "${1:?usage: tools/port_linux_package.sh OUT.tar.gz DIR}"); DIR=${2:?DIR with tomba2-launcher and tomba2-view}
cmake -S port -B build/port -G Ninja >/dev/null
cmake --build build/port
stage=$(mktemp -d)
d=$stage/Tomba2-port-linux
mkdir -p "$d"
install -m 755 build/port/tomba2 build/port/tomba2-unpack "$DIR/tomba2-view" "$DIR/tomba2-launcher" "$d/"
strip "$d/tomba2" "$d/tomba2-unpack" "$d/tomba2-view"                       # not the launcher: it would cut the PyInstaller archive
cp port/README-linux.txt "$d/README.txt"
cp THIRD_PARTY_NOTICES.md "$DIR/LICENSE-SDL2.txt" "$d/"
cp port/third_party/libchdr/LICENSE.txt "$d/LICENSE-libchdr.txt"
cp port/fonts/Chewy-LICENSE.txt "$d/LICENSE-font-Chewy.txt"
cp port/fonts/Grandstander-OFL.txt "$d/LICENSE-font-Grandstander.txt"
tar -C "$stage" --owner=0 --group=0 -czf "$OUT" Tomba2-port-linux
rm -rf "$stage"
tar -tvzf "$OUT"
sha256sum "$OUT"
