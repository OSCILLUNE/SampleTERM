# Firmware 1.3.0.12: compatibility check

**Result: SampleTERM v0.1.11 does not support 1.3.0.12.** The current release stays 1.4.0.8-only. No files or services were installed by the rejected launch.

| Check | Observation |
| --- | --- |
| Test environment | Isolated 1.3.0.12 guest with the original dm-verity checks intact, local panel `127.0.0.1:8765` (HTTP 200), stock MPC application (`ac50`) active |
| Exact release archive SHA-256 | `be0fe26e26557082bbce3a74388c15d17baead49e50ce19c58d304883886cc8b` |
| Legacy loader | Rejected the archive: `1.3.0.12 requires autorun/autorun.json at the card root` |
| Unmodified autorun guard | Ran the release's exact `autorun.sh` through the emulator's existing authorized maintenance shell with shell tracing. `/run` was tmpfs. The guest reported build `20260316145917` versus required build `20261113184400`. The script returned at that comparison before staging or servicing the mod. |
| No launch or stock interruption | Neither SampleTERM systemd unit became active, no `/run/mpc-terminal-ram` directory appeared, and `ac50` remained active. |

This was a negative compatibility test in emulation, not a physical 1.3 test and not a port. A future 1.3-supported release would need a separate documented launch/package path and independent qualification. Do not remove or weaken the existing release guard.
