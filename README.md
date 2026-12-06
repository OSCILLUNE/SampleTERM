# SampleTERM

**A Linux terminal on the AKAI MPC Sample. Type with the pads.**

SampleTERM is an unofficial OSCILLUNE mod. Run interactive Bash on the sampler’s own LCD, with the pads as a keyboard and the DATA encoder as a character picker. No computer keyboard is required.

[Project site](https://oscillune.github.io/SampleTERM/) · [User manual](docs/USER-MANUAL.md) · [Downloads](docs/DOWNLOADS.md) · [GitHub releases](https://github.com/OSCILLUNE/SampleTERM/releases)

![SampleTERM command picker showing whoami, captured in QA](docs/assets/command-picker.png)

- **SAMPLE** browses 37 tested command presets. DATA inserts text; it does not execute it.
- **Fader** moves through terminal output; **K1** resizes text; **TAP TEMPO** changes the screen theme.
- **SHIFT+B1/B2** explicitly save terminal text or a screenshot to SD. **B1** opens onboard help.

**Compatibility:** firmware **1.4.0.8** via official Developer Mode. **v0.1.11** is the local on-device baseline; **v0.1.12** passed 1.4.0.8 emulator QA, and the device owner reported successful operation on a physical MPC Sample. **1.3.0.12** did not load the package in QA and is not a support target. USB keyboard operation on physical hardware is not guaranteed.

> **Root shell.** Commands run with full access to your MPC. Back up your card, projects and samples first. SampleTERM runs from RAM, but commands you run can change the system. Unofficial software; use at your own risk.

[Build and contributor orientation](BOARDING.md) · [GPL-3.0-or-later](LICENSE) · [Third-party notices](docs/THIRD-PARTY.md) · [More from OSCILLUNE](https://github.com/OSCILLUNE/ArpeggiGator)
