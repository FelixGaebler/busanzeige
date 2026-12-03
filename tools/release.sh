#!/usr/bin/env bash
# Publish a firmware release that devices pick up over the internet.
# Usage: tools/release.sh 1.0.1   (add CRASH_TEST=1 to build a rollback test release)
set -euo pipefail
V="${1:?Version angeben, z. B. tools/release.sh 1.0.1}"
[[ "$V" =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[a-z0-9]+)?$ ]] || { echo "Version muss X.Y.Z sein"; exit 1; }
cd "$(dirname "$0")/.."
REPO=FelixGaebler/busanzeige
PIO=~/.platformio/penv/bin/pio
[ -z "$(git status --porcelain)" ] || { echo "Arbeitsverzeichnis nicht sauber"; exit 1; }
git rev-parse "v$V" >/dev/null 2>&1 && { echo "Tag v$V existiert schon"; exit 1; }

FLAGS="-DFW_VERSION=\\\"$V\\\""
[ "${CRASH_TEST:-}" = 1 ] && FLAGS="$FLAGS -DCRASH_TEST"
PLATFORMIO_BUILD_FLAGS="$FLAGS" "$PIO" run -e cyd
OUT=$(mktemp -d)
cp .pio/build/cyd/firmware.bin "$OUT/firmware.bin"
MD5=$(md5 -q "$OUT/firmware.bin" 2>/dev/null || md5sum "$OUT/firmware.bin" | cut -d' ' -f1)
cat > "$OUT/manifest.json" <<JSON
{"version":"$V","url":"https://github.com/$REPO/releases/download/v$V/firmware.bin","md5":"$MD5"}
JSON
cat "$OUT/manifest.json"

git tag "v$V"
git push origin "v$V"
gh release create "v$V" "$OUT/firmware.bin" "$OUT/manifest.json" --repo "$REPO" --title "$V" --notes "Firmware $V"
echo "Release v$V veröffentlicht."
