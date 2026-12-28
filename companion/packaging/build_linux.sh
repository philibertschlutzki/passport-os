#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
COMPANION_DIR="$(cd -- "$SCRIPT_DIR/.." && pwd)"
OUTPUT_DIR="${1:-$COMPANION_DIR/../output/studio-portable}"
WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/passport-studio-linux-XXXXXX")"
trap 'rm -rf "$WORK_DIR"' EXIT

ARCH="$(uname -m)"
VERSION="$(python3 -c "import runpy; print(runpy.run_path('$COMPANION_DIR/studio_version.py')['STUDIO_VERSION'])")"
ARCHIVE_NAME="AI-Passport-Studio-linux-${ARCH}.tar.gz"

mkdir -p "$OUTPUT_DIR"
OUTPUT_DIR="$(cd -- "$OUTPUT_DIR" && pwd)"

echo "==> Building AI Passport Studio v${VERSION} for Linux (${ARCH})"
python3 -m PyInstaller \
    --noconfirm \
    --clean \
    --workpath "$WORK_DIR/build" \
    --distpath "$WORK_DIR/dist" \
    "$SCRIPT_DIR/passport_studio_linux.spec"

BUNDLE_DIR="$WORK_DIR/dist/AI-Passport-Studio"
test -x "$BUNDLE_DIR/AI-Passport-Studio"

# Add a desktop launcher entry and icon inside the portable bundle.
cp -f "$COMPANION_DIR/ui/assets/logo.png" "$BUNDLE_DIR/logo.png"
cat > "$BUNDLE_DIR/ai-passport-studio.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=AI Passport Studio
Comment=Desktop companion app for Passport OS
Exec=AI-Passport-Studio
Icon=logo
Terminal=false
Categories=Utility;
EOF

echo "==> Smoke-testing frozen binary"
"$BUNDLE_DIR/AI-Passport-Studio" --headless-check
"$BUNDLE_DIR/AI-Passport-Studio" --esptool version

echo "==> Packaging $OUTPUT_DIR/$ARCHIVE_NAME"
tar -C "$WORK_DIR/dist" -czf "$OUTPUT_DIR/$ARCHIVE_NAME" AI-Passport-Studio
SHA256="$(sha256sum "$OUTPUT_DIR/$ARCHIVE_NAME" | awk '{print $1}')"
SIZE="$(stat -c%s "$OUTPUT_DIR/$ARCHIVE_NAME")"
printf '%s  %s\n' "$SHA256" "$ARCHIVE_NAME" > "$OUTPUT_DIR/${ARCHIVE_NAME}.sha256"

cat > "$OUTPUT_DIR/studio-linux-${ARCH}.json" <<EOF
{
  "version": "${VERSION}",
  "platform": "linux-${ARCH}",
  "file": "${ARCHIVE_NAME}",
  "size": ${SIZE},
  "sha256": "${SHA256}"
}
EOF

echo "==> Done: $OUTPUT_DIR/$ARCHIVE_NAME (${SIZE} bytes, sha256=${SHA256})"
