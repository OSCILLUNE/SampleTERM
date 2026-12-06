#!/bin/sh
set -eu
d=/run/mpc-terminal-ram
card=${1-}
taken=0
restore() {
    rc=$?
    trap - EXIT INT TERM
    systemctl stop mpc-terminal-ram.service >/dev/null 2>&1 || true
    if [ "$taken" = 1 ]; then systemctl start ac50.service || true; fi
    rm -rf "$d"
    exit "$rc"
}
trap restore EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
systemctl cat ac50.service >/dev/null
systemctl stop ac50.service
taken=1
# These are transient units. Do not mask services, change mount flags, or edit the host.
systemd-run --quiet --wait --collect --unit=mpc-terminal-ram \
  --property=Type=exec --property=StandardOutput=null --property=StandardError=null "$d/mpc-console" "$card"
