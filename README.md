# Pldjkfgew@345 OS

A hobby **x86** operating system: MBR triptych boot (cube, melody, maze), then a **1920×1080** GEOS-style desktop with textured icons, draggable windows, a **rainbow mouse cursor**, and **COMMAND.COM** — a shell that accepts plain keywords or optional **5-7-5 haiku** lines. Files live on **SigilFS** (5-byte sigils, chambers). Build and run in **QEMU** on macOS.

## Features

- **Boot show** — 512-byte MBR “triptych”: wireframe cube, PC speaker song, maze sketch (~15s)
- **Protected-mode kernel** — GDT/IDT, PMM, heap, PIT, keyboard + PS/2 mouse
- **1080p graphics** — Bochs VBE @ 1920×1080 (`-vga std`, 16MB VRAM); falls back to mode 13h (320×200)
- **Double-buffered compositor** — draw off-screen, vsync blit to LFB (when RAM allows)
- **GEOS-style shell** — menubar, left sidebar (`C:`, `PLDJK`, `GAMES`, Command), `C:\PLDJK` icon grid, taskbar
- **Window manager** — 3D frames, blue title bar, drag to move, focus on click, close/minimize buttons
- **32 program icons** — CC0 Kenney / custom `texture_atlas.png`, embedded at build time
- **30+ apps** — demos, tools, games, oracle/tarot/confession booth, and more
- **Haiku shell** — keyword dispatch always runs; valid haiku is optional; bad lines get error poems
- **SigilFS** — sigil-named files, chamber navigation, maze linked to chambers

## macOS quick start

```bash
brew install nasm qemu i686-elf-gcc i686-elf-binutils
cd SwaP_OS
make doctor    # verify toolchain
make test      # host tests (syllables + command dispatch)
make image     # build/boot/pldjk345.img
make run       # QEMU, 256 MiB RAM, cocoa display, PC speaker
```

Optional: download CC0 icon textures before `make image`:

```bash
./tools/fetch-texture.sh
make image
make run
```

See [docs/macos-dev.md](docs/macos-dev.md) for GDB, audio, and Apple Silicon notes.

**QEMU tips:** click the window to capture mouse/keyboard. Use fullscreen on smaller displays. The pointer is **rainbow-colored** and uses backing-store restore (no cursor trails).

## Boot sequence

1. **Triptych** (MBR) — cube vertices, melody, maze animation.
2. **Stage2** — enables A20, loads kernel (512 sectors → 256 KiB slot) + SigilFS, enters protected mode @ 1 MiB.
3. **Desktop** — `gfx_init()` → 1080p (or fallback), `dosmenu` shell, mouse at screen center.

Disk layout: MBR (1) + stage2 (8) + kernel (512) + SigilFS (32) → `build/pldjk345.img`.

Details: [docs/boot-protocol.md](docs/boot-protocol.md), [docs/architecture.md](docs/architecture.md), [docs/sigilfs.md](docs/sigilfs.md).

## Desktop UI

| Area | Contents |
|------|----------|
| **Menubar** | Shell · Directory · Tools · Windows · clock |
| **Sidebar** | `C:` drive · `PLDJK` folder · `GAMES` · Command shortcut |
| **Main window** | `C:\PLDJK` — icon grid (double-click to launch) |
| **Taskbar** | Trash · Command · DOS · Pldjk · status line |

Open **COMMAND.COM** from the grid or taskbar for the text shell (`C:\PLDJK>`).

### Window controls

- **Move** — drag the title bar (clamped below menubar / above taskbar)
- **Focus** — click a window; focused window gets a darker title bar
- **Close** — red **X** on the title bar, or **Esc** (COMMAND.COM stays open)
- **Animated apps** (Plasma, Star, Matrix, Fire, Mandel, Snake, SysMon, Cube, Life, DVD, Donut) repaint every frame while open

### Keyboard / mouse by app

| App | Input |
|-----|--------|
| COMMAND.COM | Type lines, **Enter** to run |
| MAZE / SNAKE / LIFE | Arrow keys when focused |
| PAINT | Mouse drag when focused |
| NOTEPAD | Typing, caret, save to SigilFS |

## Programs (icon grid)

| Icon | Opens |
|------|--------|
| COMMAND.COM | Haiku terminal shell |
| CUBE.EXE | 3D wireframe process visualizer |
| MAZE.EXE | Maze + SigilFS chambers |
| PLASMA.EXE | Plasma effect |
| STAR.EXE | Starfield |
| MATRIX.EXE | Matrix rain |
| FIRE.EXE | Fire effect |
| MANDEL.EXE | Mandelbrot |
| CLOCK.EXE | Desk clock |
| CALC.EXE | Calculator |
| NOTE.EXE | Notepad (SigilFS save) |
| FILES.EXE | SigilFS browser |
| SYSMON.EXE | Memory / uptime monitor |
| PAINT.EXE | Paint canvas |
| SNAKE.EXE | Snake |
| ABOUT.EXE | About **Pldjkfgew@345 OS** |
| SETUP.EXE | BG color, sound, font scale |
| CAL.EXE | Calendar |
| ORACLE.EXE | Oracle |
| BALL.EXE | Magic 8-Ball |
| DONUT.EXE | Spinning donut |
| DVD.EXE | DVD screensaver |
| LIFE.EXE | Conway’s Game of Life |
| TAROT.EXE | Tarot |
| GLYPH.EXE | Glyph generator |
| BOOTH.EXE | Confession booth |
| SCOPE.EXE | Wave scope |
| BELLS.EXE | Desk bells |

## COMMAND.COM shell

Type at `C:\PLDJK>` and press **Enter**.

- **Keywords** can appear anywhere in the line (e.g. `open clock`, `snake`, `help me`).
- **Haiku** — optional 5-7-5 lines; use `|` between phrases for custom verses.
- If nothing matches and the line isn’t valid haiku, you get a random **error poem**.
- Type `help` or `verse` in any line for a short in-shell summary.

### Keyword commands

| Keywords (include in your line) | Action |
|--------------------------------|--------|
| `help` · `verse` | Print command help |
| `runs` + `now` | Cube / process view |
| `syllables` + `here` | List SigilFS sigils + maze |
| `sleeping` + `task` | Task kill (stub) |
| `inscribe` | Create sigil `NEW01` |
| `invoke` · `sacred` | Read `HELP_` sigil |
| `enter` + `chamber` | Enter `ROOT_` chamber |
| `leave` + `chamber` | Leave chamber |
| `plasma` · `storm` (not `sigil`) | Plasma |
| `starfield` · `star` + `gate` | Starfield |
| `matrix` · `rain` | Matrix rain |
| `fire` + `paint` | Fire |
| `mandel` · `fractal` | Mandelbrot |
| `clear` · `cleanse` | Clear terminal |
| `banish` | Hint: close with X / Esc |
| `sigil` + `storm` | Sigil storm |
| `launcher` · `apps` | Open COMMAND.COM |
| `clock` · `time` | Clock |
| `calc` · `calculator` | Calculator |
| `notepad` · `notes` · `write` | Notepad |
| `files` · `browse` | File browser |
| `sysmon` · `monitor` · `stats` | System monitor |
| `paint` · `draw` | Paint |
| `snake` | Snake |
| `about` | About box |
| `settings` · `config` | Settings |
| `calendar` · `month` | Calendar |
| `oracle` · `god` · `godword` | Oracle |
| `eight` · `magic` · `ball` | 8-Ball |
| `donut` · `torus` | Donut |
| `dvd` · `logo` | DVD saver |
| `life` · `cells` | Game of Life |
| `tarot` · `card` | Tarot |
| `glyph` · `rune` | Glyph gen |
| `confess` · `booth` | Confession booth |
| `scope` · `wave` | Scope |
| `bells` · `chime` | Bells |

### Canonical haiku lines

| Line | Action |
|------|--------|
| `show me what runs now` | Cube / process view |
| `five syllables here` | List sigils + maze |
| `end the sleeping task` | Task kill (stub) |
| `summon the plasma storm` | Plasma |
| `open the starfield gate` | Starfield |
| `paint the screen with fire` | Fire |
| `invoke the sacred sigil` | Read HELP_ sigil |
| `open my desk clock now` | Clock |
| `summon the oracle god` | Oracle |
| `paint with holy colors` | Paint |
| `play the desktop bells` | Bells |

## Icon textures

Icons are generated by `tools/gen-icons.py` on every `make image`. See [assets/README.md](assets/README.md).

1. `assets/texture_atlas.png` — your own 32×32 grid (optional)
2. Kenney CC0 pack via `./tools/fetch-texture.sh`
3. Dungeon Crawl 32×32 fallback
4. Procedural pixels — last resort

Preview atlas: `assets/icon_atlas.png`.

## Build targets

| Target | Description |
|--------|-------------|
| `make doctor` | Verify NASM, QEMU, i686-elf-gcc/binutils |
| `make test` | Host tests (`test_syllables`, `test_dispatch_qa`) |
| `make size-mbr` | Assert MBR is exactly 512 bytes |
| `make image` | `build/pldjk345.img` (~276 KiB padded disk) |
| `make run` | QEMU: 256 MiB, std VGA, CoreAudio PC speaker, cocoa |
| `make debug` | QEMU stopped for GDB (`-s -S`) |
| `make qa` | doctor + test + image + 15s boot screendump check |
| `make clean` | Remove `build/` |

Kernel binary is padded to **512 sectors** (256 KiB slot on disk). QEMU is started with **`-m 256`** so the ~8 MiB framebuffer back-buffer can allocate from PMM.

## Project layout

```
boot/           MBR triptych, stage2 loader, boot.inc
kernel/         Entry, drivers, shell, gui/, weird/, mm/
fs/             SigilFS + VFS
include/        boot_info.h, branding.h
tools/          build-disk.sh, gen-icons.py, mk-sigilfs, fetch-texture.sh
assets/         Icon sources and atlas preview
docs/           Architecture, boot protocol, SigilFS, macOS dev
tests/          Host-side QA for syllables and command dispatch
```

## License / assets

Kernel and tools: project source as in this repo. Third-party icon PNGs are **CC0** (Kenney, Dungeon Crawl) — see [assets/README.md](assets/README.md) for optional attribution.
