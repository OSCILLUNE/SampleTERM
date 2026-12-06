# Download SampleTERM

[Project home](../README.md) · [Installation and controls](USER-MANUAL.md) · [GitHub releases](https://github.com/OSCILLUNE/SampleTERM/releases)

## SD-card package

| Version | Firmware target | Asset |
|---|---|---|
| v0.1.12 (QA and owner-reported device test) | AKAI MPC Sample **1.4.0.8**; official Developer Mode | [`SampleTERM-v0.1.12.zip`](https://github.com/OSCILLUNE/SampleTERM/releases/download/v0.1.12/SampleTERM-v0.1.12.zip) |
| v0.1.11 local baseline | Tested on-device locally on **1.4.0.8** | Not a public release asset |
| — | AKAI MPC Sample **1.3.0.12** | **Not supported by this package** |

Go to [GitHub Releases](https://github.com/OSCILLUNE/SampleTERM/releases) and choose the matching SD card asset. The v0.1.12 build passed emulator QA and the owner reported successful operation on one physical MPC Sample. The “Source code” archive is not a ready-to-copy SD card package.

Check the SHA-256 published alongside your downloaded archive:

```sh
shasum -a 256 SampleTERM-v0.1.12.zip   # macOS
sha256sum SampleTERM-v0.1.12.zip      # Linux
```

Use a dedicated or backed-up SD card. Replace or move aside the active autorun for other mods; do not combine launchers. Read the [installation steps and root warning](USER-MANUAL.md#install-launch-exit) first. No Akai firmware is required or included in the download.

## Source and licenses

SampleTERM’s own code is [GPL-3.0-or-later](../LICENSE). See the [third-party notices](../licenses/) for components with their own terms. Build instructions start in [BOARDING.md](../BOARDING.md). Use the same release tag for the exact SampleTERM and bundled Debian component source archives.
