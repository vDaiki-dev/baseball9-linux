#!/usr/bin/env bash
# Build Linux distributables: portable tar.gz + AppImage.
# Personal educational fan port. Original game/assets (c) Playus Soft.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

VER="${VERSION:-1.0.0}"
BIN="build/baseball9"
[ -x "$BIN" ] || { echo "error: $BIN missing. Run 'make' first." >&2; exit 1; }

rm -rf AppDir dist
mkdir -p AppDir/usr/bin AppDir/usr/share/baseball9 AppDir/usr/share/applications \
         AppDir/usr/share/icons/hicolor/256x256/apps AppDir/usr/lib dist

cp "$BIN" AppDir/usr/bin/baseball9
cp -r assets AppDir/usr/share/baseball9/assets

# Bundle the SDL2 runtime so the AppImage works on systems without SDL2.
SDL_LIB="$(ldd "$BIN" | awk '/libSDL2-2.0\.so\.0/ {print $3}')"
if [ -n "${SDL_LIB:-}" ] && [ -f "$SDL_LIB" ]; then
    cp -L "$SDL_LIB" AppDir/usr/lib/
fi

cat > AppDir/AppRun <<'EOF'
#!/bin/sh
HERE="$(dirname "$(readlink -f "$0")")"
export BASEBALL9_ASSETS="$HERE/usr/share/baseball9/assets/"
export LD_LIBRARY_PATH="$HERE/usr/lib:${LD_LIBRARY_PATH:-}"
exec "$HERE/usr/bin/baseball9" "$@"
EOF
chmod +x AppDir/AppRun

cat > AppDir/baseball9.desktop <<'EOF'
[Desktop Entry]
Type=Application
Name=BASEBALL 9
GenericName=Baseball Game
Comment=Personal educational fan port of BASEBALL 9
Exec=baseball9
Icon=baseball9
Categories=Game;SportsGame;
Terminal=false
EOF

if [ -f assets/ball/ball.png ]; then
    cp assets/ball/ball.png AppDir/baseball9.png
else
    cp assets/ui/logo.png AppDir/baseball9.png
fi
cp AppDir/baseball9.desktop AppDir/usr/share/applications/baseball9.desktop
cp AppDir/baseball9.png AppDir/usr/share/icons/hicolor/256x256/apps/baseball9.png

# Portable tar.gz (binary + assets, no install required).
STAGE="dist/BASEBALL-9-Linux-x86_64"
mkdir -p "$STAGE"
cp "$BIN" "$STAGE/baseball9"
cp -r assets "$STAGE/assets"
cp README.md "$STAGE/" 2>/dev/null || true
tar -C dist -czf "dist/BASEBALL-9-Linux-x86_64.tar.gz" "BASEBALL-9-Linux-x86_64"
rm -rf "$STAGE"

# AppImage via appimagetool (downloaded on first use).
TOOL="${APPIMAGETOOL:-}"
if [ -z "$TOOL" ]; then
    if command -v appimagetool >/dev/null 2>&1; then
        TOOL="$(command -v appimagetool)"
    else
        TOOL="$ROOT/.cache/appimagetool-x86_64.AppImage"
        if [ ! -x "$TOOL" ]; then
            mkdir -p "$ROOT/.cache"
            curl -fL --retry 3 -o "$TOOL" \
              "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage"
            chmod +x "$TOOL"
        fi
    fi
fi

ARCH="x86_64" APPIMAGE_EXTRACT_AND_RUN=1 "$TOOL" AppDir \
    "dist/BASEBALL-9-Linux-x86_64.AppImage"
chmod +x "dist/BASEBALL-9-Linux-x86_64.AppImage"

echo
echo "Artifacts:"
ls -lh dist/
