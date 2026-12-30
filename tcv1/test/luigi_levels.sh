# Measures every sound, four at a time, and writes src/luigi/Levels.h in order: luigi_levels.sh engine-test-program
cd "$(dirname "$0")" || exit 1; T=$(mktemp -d); for p in 0 1 2 3; do "$1" levels $p 4 > "$T/$p" & done; wait
cat "$T"/* | sort -n > "$T/all"; n=$(wc -l < "$T/all"); [ "$n" = "$(grep -c 'add("' ../src/luigi/Sounds.h)" ] && [ "$(tail -1 "$T/all" | cut -d' ' -f1)" = $((n-1)) ] || { echo "Some sounds are missing"; exit 1; }
{ printf '// Made by the test tool: how much to turn each sound up or down so they all feel equally loud\n#pragma once\nnamespace lui { inline constexpr float levels[] = { '; cut -d' ' -f2 "$T/all" | tr '\n' ',' | sed 's/,/, /g'; printf '}; }\n'; } > ../src/luigi/Levels.h; echo "$n levels written"
