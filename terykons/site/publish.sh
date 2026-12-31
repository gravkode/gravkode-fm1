#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Put the site on the internet: build it (build.py --check) and push it to the gh-pages branch, in place of what is there.
#   terykons/site/publish.sh VERSION PACKAGE.fwsc YES
# PACKAGE is the released one (the attested file of the release on GitHub). Without the word YES at the end it only builds
# and checks, into terykons/build/site-new, and says how to look at it. It stops at the first fault the check finds.
# The commit is signed as the last one on gh-pages was; that one's number is printed, with the way back to it.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
APP="$(dirname "$HERE")"
[ $# -ge 2 ] || { sed -n '3,7s/^# \{0,1\}//p' "$0"; exit 2; }
V="$1"
PKG="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"
[ -f "$PKG" ] || { echo "publish.sh: no package $2"; exit 1; }
case "$V" in *[!0-9.]*|"") echo "publish.sh: $V is no version"; exit 1;; esac
EMU="$APP/build/emu/app.wasm"              # (the site takes it as it lies there: one of an older firmware would go out unseen)
[ -f "$EMU" ] && [ -z "$(find "$APP" "$APP/../base/device" "$APP/../base/lib" "$APP/../base/include" "$APP/../base/host" "$APP/../base/web/emu" \( -name build -o -name tests -o -name site \) -prune -o \
    \( -name '*.[ch]' -o -name '*.cc' -o -name '*.js' -o -name fm1.toml \) -newer "$EMU" -print | head -1)" ] ||
    { echo "publish.sh: the emulator is older than the firmware's sources: python3 base/tools/build.py terykons --web"; exit 1; }
OUT="$APP/build/site-new"
python3 "$HERE/build.py" --out "$OUT" --pkg "$PKG" --version "$V" --check
node "$APP/tests/install_page_test.mjs" "$OUT"   # its install page in Chrome, against a stand-in FM-1
if [ "${3:-}" != "YES" ]; then
    echo
    echo "NOT published. To look at it: python3 $HERE/serve.py $OUT"
    echo "To publish it: the same command with YES at the end."
    exit 3
fi
if grep -q '"test": true' "$HERE/content/pieces.json"; then
    echo "publish.sh: content/pieces.json is still marked as test sounds (run pieces.py facts)"; exit 1
fi
grep -q "\"v\": \"$V\", \"date\": \"" "$HERE/content/changelog.json" || { echo "publish.sh: content/changelog.json has no $V with a date"; exit 1; }
[ -z "$(git -C "$APP" status --porcelain -- "$HERE" "$APP/../docs" "$APP/web")" ] || { echo "publish.sh: site, docs or web have changes that are not committed"; exit 1; }
REMOTE="$(git -C "$APP" remote get-url origin)"
SHA="$(git -C "$APP" rev-parse --short HEAD)"
git -C "$APP" fetch -q origin gh-pages
WAS="$(git -C "$APP" rev-parse FETCH_HEAD)"
NAME="$(git -C "$APP" log -1 --format=%an FETCH_HEAD)"
MAIL="$(git -C "$APP" log -1 --format=%ae FETCH_HEAD)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
cp -R "$OUT/." "$TMP/"
rm -f "$TMP/.terykons-site"
touch "$TMP/.nojekyll"
cd "$TMP"
git init -q -b gh-pages
git add -A
git -c user.name="$NAME" -c user.email="$MAIL" commit -q -m "Site for terykons $V (from $SHA)"
git push -q --force-with-lease="gh-pages:$WAS" "$REMOTE" gh-pages
echo "published. The site before it was $WAS; back to it:"
echo "  git -C $APP push --force origin $WAS:refs/heads/gh-pages"
