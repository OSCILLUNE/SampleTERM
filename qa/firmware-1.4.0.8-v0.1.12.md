# v0.1.12 on firmware 1.4.0.8 — QA smoke test

Tested the exact candidate ZIP on an isolated virtual MPC Sample using the 1.4.0.8 guest and its virtual SD card. The stock application was running before the test. The candidate's own autorun script was invoked through the lab's existing QA shell, not the on-device consent UI. The runtime observed the 1.4.0.8 build ID and firmware fingerprint.

- Host tests passed: terminal grid, real BusyBox clear sequence, scrollback, pad maps and MIDI parser.
- The independent DRM implementation displayed the 320 × 240 terminal.
- The live QA panel received changing RGB values for all 16 pads.
- SAMPLE → DATA inserted `whoami`; PLAY ran it and the RAM-based shell printed `root`.
- SHIFT+B1 and SHIFT+B2 produced an opt-in TXT and a valid JPEG on the virtual SD card, respectively.
- SHIFT+STOP restored the stock service and removed SampleTERM's runtime directory.

This checks the QA path only. Physical display behavior, the SPI repaint fallback, and physical USB remain separate tests. Firmware 1.3.0.12 remains unsupported.
