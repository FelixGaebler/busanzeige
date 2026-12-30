#!/usr/bin/env bash
# Publish a firmware release: checks, then pushes tag vX.Y. GitHub builds and publishes it
# (.github/workflows/release.yml); devices pick it up over the internet.
# Usage: tools/release.sh 1.12
set -euo pipefail
V="${1:?Version angeben, z. B. tools/release.sh 1.12}"
[[ "$V" =~ ^[0-9]+\.[0-9]+$ ]] || { echo "Version muss X.Y sein, z. B. 1.12"; exit 1; }
cd "$(dirname "$0")/.."
[ "$(git branch --show-current)" = main ] || { echo "Releases nur von main"; exit 1; }
[ -z "$(git status --porcelain --untracked-files=no)" ] || { echo "Arbeitsverzeichnis nicht sauber"; exit 1; }
git fetch -q origin main --tags
[ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] || { echo "main ist nicht auf dem Stand von GitHub (pushen/pullen)"; exit 1; }
git rev-parse "v$V" >/dev/null 2>&1 && { echo "Tag v$V existiert schon"; exit 1; }
# the release notes and the subscriber mail come from this entry
grep -qE "^## ${V//./\\.} \([0-9]{2}\.[0-9]{2}\.[0-9]{4}\)" CHANGELOG.md || { echo "CHANGELOG.md braucht einen Eintrag \"## $V (TT.MM.JJJJ)\""; exit 1; }

git tag "v$V"
git push origin "v$V"
echo "Tag v$V gepusht. GitHub baut jetzt: gh run watch \$(gh run list -w release -L1 --json databaseId -q '.[0].databaseId')"
