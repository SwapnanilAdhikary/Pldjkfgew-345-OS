#!/usr/bin/env python3
"""Build 32x32 RGBA icon atlas + kernel/gui/icon_data.c for Pldjkfgew@345 OS."""
from pathlib import Path
import struct
import zlib

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets" / "icons"
OUT_C = ROOT / "kernel" / "gui" / "icon_data.c"
OUT_H = ROOT / "kernel" / "gui" / "icons.h"
OUT_PNG = ROOT / "assets" / "icon_atlas.png"
USER_TEX = ROOT / "assets" / "texture_atlas.png"
KENNEY_DIR = ROOT / "assets" / "download" / "PNG" / "Black" / "1x"
DUNGEON_PNG = ROOT / "assets" / "download" / "DungeonCrawl.png"

ICON_W = ICON_H = 32

# Kenney Game Icons (CC0) — https://opengameart.org/content/game-icons
KENNEY_MAP = [
    "home.png",           # CMD
    "gamepad.png",        # CUBE
    "door.png",           # MAZE
    "contrast.png",       # PLASMA
    "star.png",           # STAR
    "barsVertical.png",   # MATRIX
    "exclamation.png",    # FIRE
    "zoom.png",           # MANDEL
    "gear.png",           # CLOCK
    "button1.png",        # CALC
    "export.png",         # NOTE
    "import.png",         # FILES
    "barsHorizontal.png", # SYSMON
    "film.png",           # PAINT
    "joystick.png",       # SNAKE
    "information.png",    # ABOUT
    "gear.png",           # SETUP
    "medal1.png",         # CAL
    "exclamation.png",    # ORACLE
    "buttonA.png",        # BALL
    "medal2.png",         # DONUT
    "film.png",           # DVD
    "star.png",           # LIFE
    "trophy.png",         # TAROT
    "cross.png",          # GLYPH
    "locked.png",         # BOOTH
    "barsHorizontal.png", # SCOPE
    "audioOn.png",        # BELLS
    "gamepad3.png",       # GAMES
    "cart.png",           # FOLDER
    "save.png",           # DRIVE
    "trashcan.png",       # TRASH
]

# (enum suffix, short label, base hue 0-15 VGA-ish)
ICON_DEFS = [
    ("CMD", "command", (0, 11)),
    ("CUBE", "cube", (1, 14)),
    ("MAZE", "maze", (2, 10)),
    ("PLASMA", "plasma", (5, 13)),
    ("STAR", "star", (1, 14)),
    ("MATRIX", "matrix", (2, 10)),
    ("FIRE", "fire", (4, 12)),
    ("MANDEL", "mandel", (5, 13)),
    ("CLOCK", "clock", (7, 15)),
    ("CALC", "calc", (7, 15)),
    ("NOTE", "note", (14, 0)),
    ("FILES", "files", (14, 11)),
    ("SYSMON", "sysmon", (3, 11)),
    ("PAINT", "paint", (4, 12)),
    ("SNAKE", "snake", (2, 10)),
    ("ABOUT", "about", (3, 11)),
    ("SETUP", "setup", (8, 7)),
    ("CAL", "calendar", (1, 14)),
    ("ORACLE", "oracle", (5, 13)),
    ("BALL", "ball", (8, 7)),
    ("DONUT", "donut", (5, 13)),
    ("DVD", "dvd", (4, 12)),
    ("LIFE", "life", (2, 10)),
    ("TAROT", "tarot", (5, 13)),
    ("GLYPH", "glyph", (3, 11)),
    ("BOOTH", "booth", (4, 12)),
    ("SCOPE", "scope", (3, 11)),
    ("BELLS", "bells", (14, 11)),
    ("GAMES", "games", (14, 11)),
    ("FOLDER", "folder", (14, 11)),
    ("DRIVE", "drive", (7, 15)),
    ("TRASH", "trash", (8, 7)),
]

PALETTE = [
    (0x00, 0x00, 0x00),
    (0x00, 0x00, 0xAA),
    (0x00, 0xAA, 0x00),
    (0x00, 0xAA, 0xAA),
    (0xAA, 0x00, 0x00),
    (0xAA, 0x00, 0xAA),
    (0xAA, 0x55, 0x00),
    (0xAA, 0xAA, 0xAA),
    (0x55, 0x55, 0x55),
    (0x55, 0x55, 0xFF),
    (0x55, 0xFF, 0x55),
    (0x55, 0xFF, 0xFF),
    (0xFF, 0x55, 0x55),
    (0xFF, 0x55, 0xFF),
    (0xFF, 0xFF, 0x55),
    (0xFF, 0xFF, 0xFF),
]


def rgba(r, g, b, a=255):
    return (a << 24) | (r << 16) | (g << 8) | b


def pal(c):
    r, g, b = PALETTE[c & 15]
    return r, g, b


def blank():
    return [0] * (ICON_W * ICON_H)


def put(px, x, y, color):
    if 0 <= x < ICON_W and 0 <= y < ICON_H:
        px[y * ICON_W + x] = color


def fill_rect(px, x, y, w, h, color):
    for j in range(h):
        for i in range(w):
            put(px, x + i, y + j, color)


def draw_folder(px, fg, bg):
    t = rgba(*pal(14))
    b = rgba(*pal(fg))
    s = rgba(*pal(bg))
    fill_rect(px, 4, 10, 24, 18, b)
    fill_rect(px, 4, 6, 12, 6, t)
    for i in range(ICON_W * ICON_H):
        if px[i] == 0:
            px[i] = s


def draw_exe(px, fg, bg):
    s = rgba(*pal(bg))
    b = rgba(*pal(fg))
    fill_rect(px, 6, 4, 20, 24, b)
    fill_rect(px, 10, 8, 12, 10, rgba(*pal(1)))
    fill_rect(px, 8, 22, 16, 4, rgba(0xFF, 0xFF, 0xFF))
    for i in range(ICON_W * ICON_H):
        if px[i] == 0:
            px[i] = s


def draw_drive(px):
    s = rgba(*pal(7))
    fill_rect(px, 8, 8, 16, 18, rgba(*pal(8)))
    fill_rect(px, 10, 10, 12, 4, rgba(*pal(15)))
    fill_rect(px, 12, 16, 8, 6, rgba(*pal(11)))
    for i in range(ICON_W * ICON_H):
        if px[i] == 0:
            px[i] = s


def draw_trash(px):
    s = rgba(*pal(7))
    fill_rect(px, 10, 10, 12, 14, rgba(*pal(8)))
    fill_rect(px, 8, 8, 16, 3, rgba(*pal(7)))
    put(px, 12, 6, rgba(*pal(7)))
    put(px, 19, 6, rgba(*pal(7)))
    for i in range(ICON_W * ICON_H):
        if px[i] == 0:
            px[i] = s


def draw_terminal(px):
    s = rgba(*pal(0))
    fill_rect(px, 4, 4, 24, 22, rgba(20, 20, 20))
    fill_rect(px, 6, 6, 20, 3, rgba(*pal(11)))
    for y in range(12, 22, 3):
        fill_rect(px, 6, y, 14, 2, rgba(*pal(10)))
    for i in range(ICON_W * ICON_H):
        if px[i] == 0:
            px[i] = s


def draw_special(kind, fg, bg):
    px = blank()
    if kind == "folder" or kind == "games" or kind == "files":
        draw_folder(px, fg, bg)
    elif kind == "drive":
        draw_drive(px)
    elif kind == "trash":
        draw_trash(px)
    elif kind == "command":
        draw_terminal(px)
    else:
        draw_exe(px, fg, bg)
    return px


def _pil_pixels(im):
    if hasattr(im, "get_flattened_data"):
        flat = im.get_flattened_data()
    else:
        flat = im.getdata()
    return [rgba(r, g, b, a) for r, g, b, a in flat]


def _resize_icon(im):
    from PIL import Image

    resample = Image.Resampling.NEAREST if hasattr(Image, "Resampling") else Image.NEAREST
    im = im.convert("RGBA")
    if im.size != (ICON_W, ICON_H):
        im = im.resize((ICON_W, ICON_H), resample)
    bg = Image.new("RGBA", (ICON_W, ICON_H), (220, 220, 220, 255))
    bg.paste(im, (0, 0), im)
    return _pil_pixels(bg)


def try_user_texture():
    try:
        from PIL import Image
    except ImportError:
        return None
    if not USER_TEX.is_file():
        return None
    im = Image.open(USER_TEX).convert("RGBA")
    cols = max(1, im.width // ICON_W)
    rows = (len(ICON_DEFS) + cols - 1) // cols
    need_w, need_h = cols * ICON_W, rows * ICON_H
    if im.width < need_w or im.height < need_h:
        resample = Image.Resampling.NEAREST if hasattr(Image, "Resampling") else Image.NEAREST
        im = im.resize((max(im.width, need_w), max(im.height, need_h)), resample)
    out = []
    for idx in range(len(ICON_DEFS)):
        col, row = idx % cols, idx // cols
        cell = im.crop((col * ICON_W, row * ICON_H, col * ICON_W + ICON_W, row * ICON_H + ICON_H))
        out.append(_pil_pixels(cell))
    return out


def try_kenney_icons():
    try:
        from PIL import Image
    except ImportError:
        return None
    if not KENNEY_DIR.is_dir():
        return None
    out = []
    if len(KENNEY_MAP) != len(ICON_DEFS):
        return None
    for fname in KENNEY_MAP:
        path = KENNEY_DIR / fname
        if not path.is_file():
            print(f"Kenney: missing {fname}")
            return None
        out.append(_resize_icon(Image.open(path)))
    return out


def try_dungeon_crawl_tiles():
    """32x32 tiles from Dungeon Crawl Stone Soup set (CC0, OpenGameArt)."""
    try:
        from PIL import Image
    except ImportError:
        return None
    if not DUNGEON_PNG.is_file():
        return None
    sheet = Image.open(DUNGEON_PNG).convert("RGBA")
    cols = sheet.width // ICON_W
    # Pick distinct tile indices (GUI / item-ish region)
    tile_idx = [
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
        16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    ]
    out = []
    for ti in tile_idx[: len(ICON_DEFS)]:
        tx = (ti % cols) * ICON_W
        ty = (ti // cols) * ICON_H
        if ty + ICON_H > sheet.height:
            return None
        cell = sheet.crop((tx, ty, tx + ICON_W, ty + ICON_H))
        out.append(_pil_pixels(cell))
    return out


def build_procedural():
    icons = []
    for _name, kind, (fg, bg) in ICON_DEFS:
        icons.append(draw_special(kind, fg, bg))
    return icons


def write_png(path, w, h, pixels):
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for x in range(w):
            c = pixels[y * w + x]
            raw.extend([(c >> 16) & 255, (c >> 8) & 255, c & 255, (c >> 24) & 255])
    comp = zlib.compress(bytes(raw), 9)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", comp) + chunk(b"IEND", b"")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def emit_c(icons):
    OUT_H.parent.mkdir(parents=True, exist_ok=True)
    names = [d[0] for d in ICON_DEFS]
    h = [
        "#ifndef ICONS_H",
        "#define ICONS_H",
        "#include <stdint.h>",
        "#include <stdbool.h>",
        "#define ICON_TEX_W 32",
        "#define ICON_TEX_H 32",
        "typedef enum {",
    ]
    for n in names:
        h.append(f"    ICON_{n},")
    h.append(f"    ICON_COUNT")
    h.append("} icon_id_t;")
    h.append("const uint32_t *icon_pixels(icon_id_t id);")
    h.append("void icon_draw(int x, int y, int scale, icon_id_t id, bool selected);")
    h.append("#endif")
    OUT_H.write_text("\n".join(h) + "\n")

    c = [
        '#include "icons.h"',
        '#include "gfx.h"',
        "",
    ]
    for i, px in enumerate(icons):
        c.append(f"static const uint32_t icon_{names[i].lower()}[{ICON_W * ICON_H}] = {{")
        for y in range(ICON_H):
            row = ", ".join(f"0x{v:08X}" for v in px[y * ICON_W : (y + 1) * ICON_W])
            c.append(f"    {row},")
        c.append("};")
        c.append("")
    c.append("static const uint32_t *const icon_table[ICON_COUNT] = {")
    for n in names:
        c.append(f"    icon_{n.lower()},")
    c.append("};")
    c.append("")
    c.append("const uint32_t *icon_pixels(icon_id_t id) {")
    c.append("    if ((unsigned)id >= ICON_COUNT) return icon_table[0];")
    c.append("    return icon_table[id];")
    c.append("}")
    c.append("")
    c.append("void icon_draw(int x, int y, int scale, icon_id_t id, bool selected) {")
    c.append("    if (selected) {")
    c.append("        int s = ICON_TEX_W * scale;")
    c.append("        gfx_fill_rect(x - 2, y - 2, s + 4, s + 4, 0);")
    c.append("    }")
    c.append("    gfx_blit_rgba_scaled(x, y, ICON_TEX_W, ICON_TEX_H, icon_pixels(id), scale);")
    c.append("}")
    OUT_C.write_text("\n".join(c) + "\n")


def main():
    source = "procedural"
    icons = try_user_texture()
    if icons is not None:
        source = f"user texture ({USER_TEX.name})"
    if icons is None:
        icons = try_kenney_icons()
        if icons is not None:
            source = "Kenney Game Icons (CC0, opengameart.org)"
    if icons is None:
        icons = try_dungeon_crawl_tiles()
        if icons is not None:
            source = "Dungeon Crawl 32x32 (CC0, opengameart.org)"
    if icons is None:
        icons = build_procedural()
        source = "procedural fallback"
    cols = 8
    aw, ah = cols * ICON_W, ((len(icons) + cols - 1) // cols) * ICON_H
    atlas = [0] * (aw * ah)
    for idx, px in enumerate(icons):
        col, row = idx % cols, idx // cols
        for y in range(ICON_H):
            for x in range(ICON_W):
                atlas[(row * ICON_H + y) * aw + col * ICON_W + x] = px[y * ICON_W + x]
    write_png(OUT_PNG, aw, ah, atlas)
    if not USER_TEX.is_file() or source != f"user texture ({USER_TEX.name})":
        publish_atlas()
    emit_c(icons)
    print(f"Wrote {OUT_C} ({len(icons)} icons)")
    print(f"Icon source: {source}")
    print(f"Atlas preview: {OUT_PNG}")


def publish_atlas():
    import shutil

    USER_TEX.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(OUT_PNG, USER_TEX)


if __name__ == "__main__":
    main()
