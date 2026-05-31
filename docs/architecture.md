# Architecture

```mermaid
flowchart TB
  MBR[MBR triptych 512B]
  S2[Stage2 PM loader]
  K[Kernel]
  S[Haiku shell]
  F[SigilFS VFS]
  W[Weird layer]
  MBR --> S2 --> K --> S --> F
  K --> W
  S --> W
```

## Weird layer

- **music_log** — tones on printk, keys, panic
- **maze_fs** — chamber browser rendering
- **cube_ps** — process list wireframe
