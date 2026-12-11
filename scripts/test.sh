#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build="$root/.build"
mkdir -p "$build"
for name in test-terminal test-viewport test-pad test-surface test-panel-input; do
    source_path="$root/tests/$name.c"
    if [ "$name" = test-terminal ]; then source_path="$root/tests/test_terminal.c"; fi
    "${CC:-cc}" -O2 -Wall -Wextra -I"$root/src" -o "$build/$name" "$source_path" "$root/src/terminal.c"
    "$build/$name"
done
