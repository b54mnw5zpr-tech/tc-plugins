#!/bin/bash
# Double-click to install Umbra from this folder into your own plug-in folders. Changes nothing else on your Mac.
cd "$(dirname "$0")" || exit 1
P="$HOME/Library/Audio/Plug-Ins"
for f in Umbra.vst3 Umbra.component; do [ -d "$f/Contents" ] || { echo "Can't find $f. Keep this file in the same folder as the Umbra plugins, then try again."; exit 1; }; done
put() {
  mkdir -p "$2" && rm -rf "$2/.$1.new" && cp -R "$1" "$2/.$1.new" && rm -rf "$2/$1" && mv "$2/.$1.new" "$2/$1" || return 1
  # you approved this installer, so clear the "downloaded from the internet" mark on Umbra, and only on Umbra
  if command -v xattr >/dev/null; then xattr -dr com.apple.quarantine "$2/$1" 2>/dev/null; fi
  return 0
}
if put Umbra.vst3 "$P/VST3" && put Umbra.component "$P/Components"; then
  echo; echo "Done! Umbra is installed."; echo "Quit your music app all the way (Cmd + Q), open it again, and search for Umbra."; echo "You can close this window."
else echo "Something went wrong. Send a screenshot of this window to whoever sent you Umbra."; exit 1; fi
