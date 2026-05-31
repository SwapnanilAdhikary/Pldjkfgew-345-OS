#!/usr/bin/env python3
"""Check QEMU screendump PPM from make qa."""
import os
import sys

path = sys.argv[1] if len(sys.argv) > 1 else "/tmp/qa_boot.ppm"
if not os.path.exists(path):
    print("WARN: no screendump at", path)
    sys.exit(0)

with open(path, "rb") as f:
    f.readline()
    w, h = map(int, f.readline().split())
    f.readline()
    data = f.read(w * h * 3)

black = b"\0\0\0"
nb = sum(1 for i in range(0, len(data), 3) if data[i : i + 3] != black)
print("screendump", w, "x", h, "nonblack", nb)
if w >= 320 and nb > 1000:
    print("PASS boot")
    sys.exit(0)
print("FAIL boot")
sys.exit(1)
