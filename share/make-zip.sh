#!/bin/bash
# Packs dist/Umbra-Mac.zip, the one to send to friends, from the two finished plugins in dist/
set -euo pipefail
cd "$(dirname "$0")/.."; t=$(mktemp -d); mkdir "$t/Umbra"
for k in vst3 component; do unzip -q "dist/Umbra.$k.zip" -d "$t/Umbra"; test -x "$t/Umbra/Umbra.$k/Contents/MacOS/Umbra"; done
rm -rf "$t/Umbra/__MACOSX"; cp "share/Install Umbra.command" "share/Read me first.txt" "$t/Umbra/"; chmod +x "$t/Umbra/Install Umbra.command"
rm -f dist/Umbra-Mac.zip; out="$PWD/dist/Umbra-Mac.zip"; (cd "$t" && zip -qry "$out" Umbra); rm -rf "$t"
bash share/make-sums.sh
