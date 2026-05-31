# Pldjkfgew@345 OS

An OS that boots into three acts — spinning cube, song, maze — then becomes a GEOS-style graphical desktop with a haiku shell and SigilFS.

## macOS quick start

```bash
brew install nasm qemu i686-elf-gcc i686-elf-binutils
cd SwaP_OS
make doctor
make test
make image
make run
```

See [docs/macos-dev.md](docs/macos-dev.md) for GDB, audio, and Apple Silicon notes.

## Boot sequence

1. **Triptych** (~15s): wireframe cube vertices, melody, maze sketch (MBR).
2. **Kernel** loads from disk (256-sector slot, SigilFS @ LBA 265).
3. **Desktop**: **1920×1080** via Bochs VBE (falls back to 320×200 if VBE is unavailable), mouse, dock icons.

**Input:** Click the QEMU window. `make run` uses `-vga std` with 16MB video RAM for 1080p. Fullscreen QEMU helps on smaller displays.

Type in the **Haiku Terminal** window. Use the dock (bottom) or haiku commands to open apps.

## Desktop (1920×1080)

| Dock icon | Opens |
|-----------|--------|
| Term | Haiku terminal (focused by default) |
| Cube | Spinning 3D wireframe process visualizer |
| Maze | Generated maze linked to SigilFS chambers |
| Plsm / Star / Mtrx / Fire / Apps | Visual demos + full app launcher |

- **Apps launcher:** Clock, Calc, Notepad, Files, SysMon, Paint, Snake, About, Settings, Calendar, Oracle, 8-Ball, Donut, DVD, Life, Tarot, GlyphGen, Confess, Scope, Bells, and more.
- **Mouse:** click the QEMU window first; use the dock or launcher; click a title bar to focus.
- **Close apps:** red **[X]** on the title bar, or **Esc** (terminal cannot be closed).
- **Terminal:** type a line and press **Enter**. **Keywords always run** (e.g. `open clock`, `snake`, `oracle`). Valid 5-7-5 haiku is optional flavor; unknown lines get an error poem.
- **Maze / Snake / Life:** arrow keys when focused; Paint uses mouse drag.

## Haiku shell (5 | 7 | 5 syllables)

| Haiku | Action |
|-------|--------|
| `show me what runs now` | Cube / process view |
| `five syllables here` | List sigils + maze |
| `end the sleeping task` | kill |
| `summon the plasma storm` | Plasma app |
| `open the starfield gate` | Starfield |
| `paint the screen with fire` | Fire effect |
| `invoke the sacred sigil` | Read HELP_ sigil |

Use `|` between phrases for custom haiku.

## Build targets

- `make doctor` — verify Homebrew toolchain
- `make size-mbr` — enforce 512-byte MBR
- `make image` — `build/pldjk345.img` (512 KiB)
- `make run` — QEMU (PC speaker via CoreAudio, `-display cocoa`)
- `make debug` — QEMU + GDB stub

## Layout

MBR triptych → stage2 (LBA reads, protected mode) → kernel @ 1MB → graphics desktop → SigilFS @ 0x90000.
