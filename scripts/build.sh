#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build="$root/.build"
mkdir -p "$build"
cd "$root/src"
"${ZIG:-zig}" cc -target aarch64-linux-musl -static -O2 -g0 -Wall -Wextra \
    -o "$build/mpc-console" mpc_console.c stb_encode.c terminal.c hw.c -pthread -lm
"${LLVM_OBJCOPY:-llvm-objcopy}" --strip-debug "$build/mpc-console"

printf '%s\n' "$build/mpc-console"
