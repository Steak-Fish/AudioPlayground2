#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_DIR="$PROJECT_DIR/bin"
APP_NAME="AudioPlayground2"
APP_DIR="$PROJECT_DIR/$APP_NAME.AppDir"
OUTPUT_DIR="$PROJECT_DIR/dist"

if [[ ! -f "$BIN_DIR/$APP_NAME" ]]; then
    echo "Error: Executable not found."
    exit 1
fi

rm -rf "$APP_DIR"
mkdir -p "$APP_DIR/usr/bin" "$OUTPUT_DIR"

cp -a "$BIN_DIR/." "$APP_DIR/usr/bin/"

mkdir -p "$APP_DIR/usr/share/applications"
mkdir -p "$APP_DIR/usr/share/icons/hicolor/scalable/apps"

cat > "$APP_DIR/usr/share/applications/$APP_NAME.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Audio Playground 2
Exec=$APP_NAME
Icon=$APP_NAME
Categories=AudioVideo;Audio;
Terminal=false
EOF

cat > "$APP_DIR/usr/share/icons/hicolor/scalable/apps/$APP_NAME.svg" <<'EOF'
<svg xmlns="http://www.w3.org/2000/svg"
     width="256" height="256" viewBox="0 0 256 256">
  <defs>
    <linearGradient id="waveGradient"
                    x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%" stop-color="#55D6FF"/>
      <stop offset="100%" stop-color="#916BFF"/>
    </linearGradient>
  </defs>
  <rect x="8" y="8" width="240" height="240"
        rx="48" fill="#202020"/>
  <path d="M40 128 H65 L85 75 L115 180 L145 95 L170 150 L190 128 H216"
        fill="none"
        stroke="url(#waveGradient)"
        stroke-width="12"
        stroke-linecap="round"
        stroke-linejoin="round"/>
</svg>
EOF

cat > "$APP_DIR/AppRun" <<'EOF'
#!/usr/bin/env bash
HERE="$(dirname "$(readlink -f "$0")")"

export LD_LIBRARY_PATH="$HERE/usr/bin:$HERE/usr/lib:${LD_LIBRARY_PATH:-}"

exec "$HERE/usr/bin/AudioPlayground2" "$@"
EOF

chmod +x "$APP_DIR/AppRun"

export LINUXDEPLOY_EXCLUDED_LIBRARIES='libvulkan.so*'
export NO_STRIP=1
export APPIMAGE_EXTRACT_AND_RUN=1
"$PROJECT_DIR/tools/linuxdeploy" --appdir "$APP_DIR" --output appimage

# Move generated AppImage.
find "$PROJECT_DIR" -maxdepth 1 -type f \
    -name '*.AppImage' -exec mv -t "$OUTPUT_DIR" {} +

echo "AppImage created in $OUTPUT_DIR"