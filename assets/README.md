# Pldjkfgew@345 OS icon textures

Icons are **downloaded at build time** from free CC0 sources (see `tools/fetch-texture.sh`).

## Quick start

```bash
./tools/fetch-texture.sh   # downloads + generates icons
make image
make run
```

## Sources (automatic priority)

1. **`assets/texture_atlas.png`** — your own 32×32 grid (if you place it here first)
2. **[Kenney Game Icons](https://opengameart.org/content/game-icons)** (CC0) — UI-style PNGs, resized to 32×32
3. **[Dungeon Crawl 32×32](https://opengameart.org/content/dungeon-crawl-32x32-tiles)** (CC0) — fallback tile sheet
4. Procedural pixels — last resort

## Your own sheet

- Grid of **32×32** cells, row-major, same order as `ICON_DEFS` in `tools/gen-icons.py`
- RGBA; magenta `#FF00FF` = transparent in-game

```bash
cp my_icons.png assets/texture_atlas.png
python3 tools/gen-icons.py
make image
```

## Attribution (optional)

Kenney assets: credit [Kenney.nl](https://kenney.nl) — not required (CC0).

Dungeon Crawl tiles: [OpenGameArt.org](https://opengameart.org/content/dungeon-crawl-32x32-tiles) — not required (CC0).
