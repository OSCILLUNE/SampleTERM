#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
if [ "$#" -ne 3 ]; then
    echo "Usage: scripts/package.sh /path/to/bash.deb /path/to/libtinfo6.deb /output/SampleTERM-vX.Y.Z.zip" >&2
    exit 2
fi
bash_deb=$1
tinfo_deb=$2
dest=$3
case "$dest" in /*) ;; *) dest="$PWD/$dest";; esac
case "$bash_deb" in /*) ;; *) bash_deb="$PWD/$bash_deb";; esac
case "$tinfo_deb" in /*) ;; *) tinfo_deb="$PWD/$tinfo_deb";; esac
checksum() {
    if command -v sha256sum >/dev/null 2>&1; then sha256sum "$@"; else shasum -a 256 "$@"; fi
}
(cd "$root" && printf '%s  %s\n' "$(checksum "$bash_deb" | awk '{print $1}')" bash.deb \
                            "$(checksum "$tinfo_deb" | awk '{print $1}')" libtinfo6.deb \
        | diff -u packaging/DEBIAN-BINARIES.sha256 -)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/terminal-ram" "$(dirname "$dest")"
cp "$root/packaging/autorun.sh" "$root/packaging/MPC-TERMINAL-KLAWISZE.txt" "$tmp/"
cp "$root/packaging/terminal-ram/bash-launch" "$root/packaging/terminal-ram/supervisor.sh" "$tmp/terminal-ram/"
cp "$root/.build/mpc-console" "$tmp/terminal-ram/"
ar p "$bash_deb" data.tar.xz | tar -xJOf - ./bin/bash > "$tmp/terminal-ram/bash.bin"
ar p "$tinfo_deb" data.tar.xz | tar -xJOf - ./lib/aarch64-linux-gnu/libtinfo.so.6.4 > "$tmp/terminal-ram/libtinfo.so.6"
for f in "$root"/licenses/*.txt; do cp "$f" "$tmp/terminal-ram/"; done
cp "$root/LICENSE" "$tmp/terminal-ram/GPL-3.0.txt"
cp "$root/packaging/SOURCE-NOTICE.txt" "$tmp/terminal-ram/"
chmod 755 "$tmp/autorun.sh" "$tmp/terminal-ram/mpc-console" "$tmp/terminal-ram/bash.bin" "$tmp/terminal-ram/bash-launch" "$tmp/terminal-ram/supervisor.sh"
(cd "$tmp/terminal-ram" && checksum mpc-console bash.bin libtinfo.so.6 bash-launch supervisor.sh > SHA256SUMS)
test ! -e "$dest" || { echo "Refusing to overwrite: $dest" >&2; exit 2; }
(cd "$tmp" && COPYFILE_DISABLE=1 zip -X -q -r "$dest" autorun.sh terminal-ram MPC-TERMINAL-KLAWISZE.txt)
