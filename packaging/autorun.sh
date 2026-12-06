#!/bin/sh
# MPC Sample physical 1.4.0.8 only. Stage to verified tmpfs; exports only on explicit key presses.
set -eu
[ "$(id -u)" -eq 0 ] || exit 0
[ "$(stat -f -c %T /run)" = tmpfs ] || exit 0
[ "$(cat /etc/version)" = 20261113184400 ] || exit 0
actual=$(dd if='/usr/bin/MPC Sample' bs=4096 count=1 2>/dev/null | sha256sum | cut -d' ' -f1)
[ "$actual" = 2b1ce171e951c90bf08cf375d7db9065f1782745b07a436bb2d22fdaabba0af0 ] || exit 0
# Do not leave service-manager logs on disk. Refuse persistent journal configurations.
if [ -d /var/log/journal ] && [ "$(stat -f -c %T /var/log/journal)" != tmpfs ]; then exit 0; fi
if pidof syslogd rsyslogd syslog-ng >/dev/null 2>&1; then exit 0; fi
test -c /dev/dri/card0 && test -c /dev/ptmx
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
src=$root/terminal-ram
d=/run/mpc-terminal-ram
umask 077
mkdir "$d" || exit 0
trap 'rc=$?; if [ "$rc" -ne 0 ]; then rm -rf "$d"; fi' EXIT
for f in mpc-console bash.bin libtinfo.so.6 bash-launch supervisor.sh SHA256SUMS; do
    cp "$src/$f" "$d/$f"
done
(cd "$d" && sha256sum -c SHA256SUMS >/dev/null)
chmod 755 "$d" "$d/mpc-console" "$d/bash.bin" "$d/bash-launch"
chmod 700 "$d/supervisor.sh"
chmod 644 "$d/libtinfo.so.6"
LD_LIBRARY_PATH="$d" "$d/bash.bin" --version >/dev/null
mkdir "$d/home" "$d/tmp"
systemd-run --quiet --no-block --collect --unit=mpc-terminal-ram-supervisor \
  --property=After=az01-script-runner.service --property=StandardOutput=null \
  --property=StandardError=null "$d/supervisor.sh" "$root"
