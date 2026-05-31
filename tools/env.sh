#!/bin/sh
# Source: . tools/env.sh
BREW_PREFIX="$(brew --prefix 2>/dev/null)"
export PATH="${BREW_PREFIX}/opt/i686-elf/bin:${BREW_PREFIX}/opt/i686-elf-gcc/bin:${BREW_PREFIX}/opt/i686-elf-binutils/bin:$PATH"
