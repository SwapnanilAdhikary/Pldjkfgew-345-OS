#!/bin/sh
# Download CC0 icon packs and rebuild embedded textures for Pldjkfgew@345 OS.
set -e
cd "$(dirname "$0")/.."
DL=assets/download
mkdir -p "$DL"

echo "=== Kenney Game Icons (CC0) ==="
ZIP="$DL/Kenney_gameIcons.zip"
if [ ! -f "$ZIP" ]; then
  curl -fsSL -o "$ZIP" \
    "https://opengameart.org/sites/default/files/Kenney_gameIcons.zip" \
    || { echo "Kenney download failed"; exit 1; }
fi
if [ ! -d "$DL/PNG/Black/1x" ]; then
  unzip -qo "$ZIP" -d "$DL"
fi

echo "=== Dungeon Crawl 32x32 tiles (CC0, optional fallback) ==="
DC="$DL/DungeonCrawl.png"
if [ ! -f "$DC" ]; then
  curl -fsSL -o "$DC" \
    "https://opengameart.org/sites/default/files/DungeonCrawl_ProjectUtumnoTileset.png" \
    || echo "WARN: Dungeon Crawl download skipped"
fi

echo "=== Build icon atlas + kernel/gui/icon_data.c ==="
python3 tools/gen-icons.py
echo "Done. Run: make image"
