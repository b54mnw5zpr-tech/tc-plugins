#!/bin/bash
# Puts the newest Umbra into this Mac's plug-in folders. Nothing keeps running afterwards; run it again to update.
main() {
  set -euo pipefail
  local base="${PLUGIN_BASE:-https://raw.githubusercontent.com/b54mnw5zpr-tech/tc-plugins/main/dist}" plugins="$HOME/Library/Audio/Plug-Ins" t kind dir
  [ "$(uname)" = Darwin ] || [ -n "${PLUGIN_TEST:-}" ] || { echo "Umbra only runs on a Mac for now."; exit 1; }
  t=$(mktemp -d); trap "rm -rf '$t'" EXIT
  for kind in vst3 component; do   # get and check both before touching anything
    echo "Getting Umbra.$kind..."
    { curl -fsSL --retry 3 --retry-delay 2 "$base/Umbra.$kind.zip" -o "$t/$kind.zip" 2>/dev/null || curl -fsSL --retry 3 --retry-delay 2 -H "Accept: application/vnd.github.raw" "${PLUGIN_API:-https://api.github.com/repos/b54mnw5zpr-tech/tc-plugins/contents/dist}/Umbra.$kind.zip" -o "$t/$kind.zip"; } && unzip -q "$t/$kind.zip" -d "$t" && [ -d "$t/Umbra.$kind/Contents" ] || { echo "The download didn't work. Check the internet and try again."; exit 1; }
  done
  for kind in vst3 component; do
    case $kind in vst3) dir="$plugins/VST3";; *) dir="$plugins/Components";; esac
    mkdir -p "$dir"; rm -rf "$dir/Umbra.$kind"; mv "$t/Umbra.$kind" "$dir/"
  done
  echo "Done. Umbra is installed. Quit your music app all the way, open it again, and search for Umbra."
}
main
