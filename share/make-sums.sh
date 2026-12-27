#!/bin/bash
# Lists what is current in dist/. TC's Mac reads this small file first and only downloads what changed. Run after changing anything in dist/.
set -euo pipefail
cd "$(dirname "$0")/../dist"
for f in *.amxd *.zip; do echo "$(cksum < "$f") $f"; done > sums.txt
