#!/bin/sh
set -e
cd "$(dirname "$0")/.."
OUT="${1:-build/sigilfs.bin}"
mkdir -p build
clang -std=c11 -Wall -o build/mk_sigilfs tools/mk-sigilfs.c
./build/mk_sigilfs
