# Boot protocol

| Stage | Address | Role |
|-------|---------|------|
| MBR | `0x7C00` | Triptych: cube+song, maze, load stage2 |
| Stage2 | `0x7E00` | A20, GDT, PM, load kernel + SigilFS |
| Kernel | `0x100000` | Entry `kernel_entry` |
| SigilFS buffer | `0x7000` | 32 sectors loaded by stage2 |
| Boot info | `0x9000` | `boot_info_t` magic `TRNY` |

## Disk layout (LBA)

| LBA | Content |
|-----|---------|
| 0 | MBR (512 bytes) |
| 1–8 | Stage2 |
| 9–72 | Kernel binary |
| 73–104 | SigilFS partition |

## Handoff

Stage2 calls kernel with `ebx = boot_info_t *`.
