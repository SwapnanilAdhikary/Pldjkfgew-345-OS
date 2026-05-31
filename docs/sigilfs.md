# SigilFS

Files have no names — only a **5-byte ASCII sigil**.

## On-disk layout

- Block 0: superblock (`TRNY` magic)
- Block 1: inode table
- Block 2+: data blocks (4 KiB)

## Chambers

A chamber sigil (`flags & 2`) lists child sigils. The shell navigates chambers; the maze UI renders chamber layout.

## Seed sigils

- `ROOT_` — root chamber
- `HELP_` — help text file
- `DEMO_` — demo chamber marker

Built with `tools/mk-sigilfs.c` → `build/sigilfs.bin`.
