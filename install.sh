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
DEST="$DEST"
STATE="$HOMEDIR"
U
cat >> "$HOMEDIR/update.sh" <<'U'
T=$(mktemp -d) || exit 1
trap 'rm -rf "$T"' EXIT
curl -fsSL --retry 5 --retry-delay 2 --max-time 30 "$BASE/manifest.txt" -o "$T/manifest" || exit 1
while IFS= read -r f || [ -n "$f" ]; do
  case "$f" in ""|*/*|.*) continue;; *.amxd|*.vst3.zip|*.component.zip) ;; *) continue;; esac
  curl -fsSL --retry 5 --retry-delay 2 --max-time 60 "$BASE/${f// /%20}" -o "$T/new" || continue
  case "$f" in *.zip)
    sum=$(cksum < "$T/new"); stamp="$STATE/$f.installed"
    case "$f" in *.vst3.zip) d="$HOME/Library/Audio/Plug-Ins/VST3";; *) d="$HOME/Library/Audio/Plug-Ins/Components";; esac
    name="${f%.zip}"
    [ -d "$d/$name" ] && [ "$(cat "$stamp" 2>/dev/null)" = "$sum" ] && continue
    rm -rf "$T/x"; mkdir -p "$T/x" "$d"
    unzip -q "$T/new" -d "$T/x" || continue             # never install a broken download
    [ -d "$T/x/$name/Contents" ] || continue
    rm -rf "$d/$name" && mv "$T/x/$name" "$d/$name" && echo "$sum" > "$stamp" && echo "$(date) updated $name"
    continue;;
  esac
  [ "$(head -c 4 "$T/new")" = "ampf" ] || continue      # never install a broken download
  cmp -s "$T/new" "$DEST/$f" && continue
  cp "$T/new" "$DEST/.$f.tmp" && mv "$DEST/.$f.tmp" "$DEST/$f" && echo "$(date) updated $f"
done < "$T/manifest"
U
chmod +x "$HOMEDIR/update.sh"
"$HOMEDIR/update.sh" || echo "GitHub is busy right now. No problem: your Mac will keep trying by itself."
[ "$(uname)" = Darwin ] || { echo "Not a Mac: skipped the background job"; exit 0; }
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
echo "Done. Plugins now update themselves. In Live: User Library > Presets > Audio Effects > Max Audio Effect"
