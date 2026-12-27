#!/bin/bash
# One-time Mac setup: bash install.sh OWNER/REPO
# Installs a small background job that keeps the plugins in Live's User Library current.
set -euo pipefail
REPO="${1:?usage: install.sh OWNER/REPO}"
[[ "$REPO" =~ ^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$ ]] || { echo "Bad repo name"; exit 1; }
BASE="${PLUGIN_BASE:-https://raw.githubusercontent.com/$REPO/main/dist}"
HOMEDIR="$HOME/Library/Application Support/TC Plugins"
DEST="$HOME/Music/Ableton/User Library/Presets/Audio Effects/Max Audio Effect"
mkdir -p "$HOMEDIR" "$DEST"
cat > "$HOMEDIR/update.sh" <<U
#!/bin/bash
BASE="$BASE"
API="${PLUGIN_API:-https://api.github.com/repos/$REPO/contents/dist}"
DEST="$DEST"
STATE="$HOMEDIR"
U
cat >> "$HOMEDIR/update.sh" <<'U'
T=$(mktemp -d) || exit 1
trap 'rm -rf "$T"' EXIT
# GitHub's download server is sometimes busy (error 503), so there is a second way to get each file
get() {
  curl -fsSL --retry 3 --retry-delay 2 --max-time 90 "$BASE/$1" -o "$2" 2>/dev/null ||
  curl -fsSL --retry 3 --retry-delay 2 --max-time 90 -H "Accept: application/vnd.github.raw" "$API/$1" -o "$2"
}
get manifest.txt "$T/manifest" || exit 1
get sums.txt "$T/sums" || exit 1   # a small list of what is current, so nothing big is downloaded unless it changed
bad=0
while IFS= read -r f || [ -n "$f" ]; do
  case "$f" in ""|*/*|.*) continue;; *.amxd|*.vst3.zip|*.component.zip) ;; *) continue;; esac
  sum=$(while read -r a b n; do [ "$n" = "$f" ] && echo "$a $b"; done < "$T/sums")
  [ -n "$sum" ] || { bad=1; continue; }
  fetch() { get "${f// /%20}" "$T/new" && [ "$(cksum < "$T/new")" = "$sum" ]; }   # never install a broken or half-finished download
  case "$f" in *.zip)
    stamp="$STATE/$f.installed"
    case "$f" in *.vst3.zip) d="$HOME/Library/Audio/Plug-Ins/VST3";; *) d="$HOME/Library/Audio/Plug-Ins/Components";; esac
    name="${f%.zip}"
    [ -d "$d/$name" ] && [ "$(cat "$stamp" 2>/dev/null)" = "$sum" ] && continue
    fetch || { bad=1; continue; }
    rm -rf "$T/x"; mkdir -p "$T/x" "$d"
    unzip -q "$T/new" -d "$T/x" || { bad=1; continue; }
    [ -d "$T/x/$name/Contents" ] || { bad=1; continue; }
    rm -rf "$d/$name" && mv "$T/x/$name" "$d/$name" && echo "$sum" > "$stamp" && echo "$(date) updated $name"
    continue;;
  esac
  [ -f "$DEST/$f" ] && [ "$(cksum < "$DEST/$f")" = "$sum" ] && continue
  fetch || { bad=1; continue; }
  cp "$T/new" "$DEST/.$f.tmp" && mv "$DEST/.$f.tmp" "$DEST/$f" && echo "$(date) updated $f"
done < "$T/manifest"
exit $bad
U
chmod +x "$HOMEDIR/update.sh"
if "$HOMEDIR/update.sh"; then R="All set. You have the newest version of everything."; else R="GitHub is busy right now, so you do NOT have the newest version yet. Your Mac will keep trying by itself every 2 minutes."; fi
[ "$(uname)" = Darwin ] || { echo "$R"; echo "Not a Mac: skipped the background job"; exit 0; }
P="$HOME/Library/LaunchAgents/com.tcplugins.update.plist"
mkdir -p "$HOME/Library/LaunchAgents"
cat > "$P" <<X
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>Label</key><string>com.tcplugins.update</string>
<key>ProgramArguments</key><array><string>/bin/bash</string><string>$HOMEDIR/update.sh</string></array>
<key>RunAtLoad</key><true/>
<key>StartInterval</key><integer>120</integer>
<key>StandardOutPath</key><string>$HOMEDIR/update.log</string>
<key>StandardErrorPath</key><string>$HOMEDIR/update.log</string>
</dict></plist>
X
launchctl unload "$P" 2>/dev/null || true
launchctl load "$P"
echo; echo "$R"
echo "Quit Ableton all the way (Cmd + Q) and open it again."
