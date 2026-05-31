#!/bin/sh
set -e
cd "$(dirname "$0")/.."
BUILD=build
KERNEL_SECTORS=512
SIGILFS_SECTORS=32
mkdir -p "$BUILD"

pad_sector() {
  f="$1"
  sz=$(wc -c < "$f" | tr -d ' ')
  rem=$((sz % 512))
  if [ "$rem" -ne 0 ]; then
    dd if=/dev/zero bs=1 count=$((512 - rem)) 2>/dev/null >> "$f"
  fi
}

pad_to_sectors() {
  f="$1"
  sectors="$2"
  need=$((sectors * 512))
  sz=$(wc -c < "$f" | tr -d ' ')
  if [ "$sz" -gt "$need" ]; then
    echo "FATAL: $f is $sz bytes, max $need ($sectors sectors)" >&2
    exit 1
  fi
  if [ "$sz" -lt "$need" ]; then
    dd if=/dev/zero bs=1 count=$((need - sz)) 2>/dev/null >> "$f"
  fi
}

pad_sector "$BUILD/mbr.bin"
pad_sector "$BUILD/stage2.bin"
pad_to_sectors "$BUILD/kernel.bin" "$KERNEL_SECTORS"
test -f "$BUILD/sigilfs.bin" || ./tools/mk-sigilfs.sh "$BUILD/sigilfs.bin"
pad_to_sectors "$BUILD/sigilfs.bin" "$SIGILFS_SECTORS"

# Layout: mbr(1) + stage2(8) + kernel(512) + sigilfs(32) = 553 sectors
cat "$BUILD/mbr.bin" \
    "$BUILD/stage2.bin" \
    "$BUILD/kernel.bin" \
    "$BUILD/sigilfs.bin" > "$BUILD/pldjk345.img"

need=$((512 * 512))
sz=$(wc -c < "$BUILD/pldjk345.img" | tr -d ' ')
if [ "$sz" -lt "$need" ]; then
  dd if=/dev/zero bs=1 count=$((need - sz)) 2>/dev/null >> "$BUILD/pldjk345.img"
fi

echo "Built $BUILD/pldjk345.img ($(wc -c < "$BUILD/pldjk345.img" | tr -d ' ') bytes)"
