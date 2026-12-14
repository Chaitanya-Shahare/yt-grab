#!/bin/sh
# Build a universal release, publish it on GitHub, and bump the Homebrew cask.
#   1. Bump VERSION in CMakeLists.txt and commit.
#   2. Run scripts/release.sh
set -e
cd "$(dirname "$0")/.."

REPO="Chaitanya-Shahare/yt-grab"
TAP="Chaitanya-Shahare/homebrew-tap"
VERSION=$(sed -nE 's/^project\(YTGrab VERSION ([0-9.]+)\).*/\1/p' CMakeLists.txt)
TAG="v$VERSION"
ZIP="dist/YT-Grab-$VERSION.zip"
ART="build-release/YTGrab_artefacts/Release"

[ -n "$VERSION" ] || { echo "Couldn't read VERSION from CMakeLists.txt"; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "Commit your changes first."; exit 1; }

echo "==> Building $TAG (arm64 + x86_64)"
rm -rf build-release dist
cmake -B build-release -DCMAKE_BUILD_TYPE=Release -DYTGRAB_INSTALL_AFTER_BUILD=OFF
cmake --build build-release --config Release -j "$(sysctl -n hw.ncpu)"

echo "==> Signing (ad-hoc) and zipping"
mkdir -p dist/stage
cp -R "$ART/AU/YT Grab.component" "$ART/VST3/YT Grab.vst3" dist/stage/
for b in dist/stage/*; do codesign --force --deep --sign - "$b"; done
(cd dist/stage && zip -qry "../$(basename "$ZIP")" "YT Grab.component" "YT Grab.vst3")
SHA=$(shasum -a 256 "$ZIP" | cut -d' ' -f1)
echo "    $ZIP  sha256=$SHA"

echo "==> Publishing GitHub release $TAG"
git push origin HEAD
gh release create "$TAG" "$ZIP" --repo "$REPO" --title "YT Grab $VERSION" \
  --notes "Install or update: \`brew upgrade --cask chaitanya-shahare/tap/yt-grab\` (first time: \`brew install --cask chaitanya-shahare/tap/yt-grab\`). Manual install steps are in the README."

echo "==> Updating Homebrew cask"
TMP=$(mktemp -d)
gh repo clone "$TAP" "$TMP/tap" -- -q
sed -i '' -E "s/^  version \".*\"/  version \"$VERSION\"/; s/^  sha256 \".*\"/  sha256 \"$SHA\"/" "$TMP/tap/Casks/yt-grab.rb"
git -C "$TMP/tap" commit -qam "yt-grab $VERSION"
git -C "$TMP/tap" push -q
rm -rf "$TMP"

echo "Done. Released $TAG and updated $TAP."
