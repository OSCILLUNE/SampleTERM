<div align="center">

<a href="https://oscillune.github.io/"><img src="docs/assets/oscillune-home.svg" alt="OSCILLUNE · Studio home" width="172" height="32"></a>

<img src="docs/assets/sampleterm-banner.webp" alt="SampleTERM and SampleCHECK by OSCILLUNE: the original MPC and terminal artwork with the blue SampleCHECK scanner mascot facing inward" width="760">

# SampleTERM

**A pad-operated Linux terminal and on-device diagnostics for the AKAI MPC Sample.**

`BASH AS ROOT` · `PAD KEYBOARD` · `50 COMMAND PRESETS` · `SD EXPORTS`

**Latest public build: [v0.2.0](https://github.com/OSCILLUNE/SampleTERM/releases/tag/v0.2.0)** · **Firmware 1.4.0.8** · Official Developer Mode

[User manual](https://oscillune.github.io/SampleTERM/user-manual.html) · [Project site](https://oscillune.github.io/SampleTERM/) · [Public SD-card ZIP v0.2.0](https://github.com/OSCILLUNE/SampleTERM/releases/download/v0.2.0/SampleTERM-v0.2.0.zip) · [Changelog](CHANGELOG.md)

[Install](#installation) · [Watch demos](#interface) · [SampleCHECK](#samplecheck) · [Controls](#controls) · [Download](#download)

**Support SampleTERM:** [Ko-fi](https://ko-fi.com/arpeggigator) · [GitHub Sponsors](https://github.com/sponsors/OSCILLUNE)

</div>

---

## ⚠️ Root access — use at your own risk

SampleTERM opens a real **root shell**. Commands you run can change files on the MPC. Back up your SD card, projects and samples first. The mod itself runs from RAM and saves transcripts, images or diagnostic reports to SD only when you request an export. It does not flash firmware.

## What it is

SampleTERM is an unofficial OSCILLUNE mod. Type with the pads, finish paths with **NOTE REPEAT** (Tab), and insert any of **50 command presets** with **DATA**. Bash runs on the sampler’s own LCD, without an external keyboard.

### New in v0.2.0

- **SampleCHECK:** eight tools for system, storage, USB, network, audio, LCD, pad and control checks. Save the current screen or one combined text report right to SD.
- **Faster typing:** dedicated Tab, `/` and `-` keys; repeat Backspace; a character map that stays open after releasing SHIFT; 13 additional presets.
- **Better feedback:** A/B/C bank lights, live SD mount status, 11-page Help, a skippable CRT intro, three new LCD themes, and more animations for the pads, panel buttons and RGB fader LED.

See the [complete v0.2.0 changelog](CHANGELOG.md#v020) or the [SampleCHECK workflow](docs/USER-MANUAL.md#samplecheck).

## Installation

On **1.4.0.8**, use the official Developer Mode loader and a backed-up SD card. Move the previous active autorun aside before copying the contents of the SampleTERM ZIP. Start with the [installation and rollback instructions](docs/USER-MANUAL.md#install-launch-exit).

Firmware **1.3.0.12** is not supported. The owner tested the pre-release SD build on physical MPC Sample. The public build replaces one preset with the BusyBox-compatible `ip link`; this final package was verified in the 1.4.0.8 emulator. For the older v0.1.12 package, use the [versioned manual](https://github.com/OSCILLUNE/SampleTERM/blob/v0.1.12/docs/USER-MANUAL.md).

## Interface

<div align="center">

<a href="docs/assets/demo-v020/command-picker.gif"><img src="docs/assets/demo-v020/command-picker.gif" alt="50-command picker on the virtual MPC Sample LCD" width="300"></a>
<a href="docs/assets/demo-v020/samplecheck.gif"><img src="docs/assets/demo-v020/samplecheck.gif" alt="SampleCHECK menu on the virtual MPC Sample LCD" width="300"></a>

<em>SampleTERM v0.2.0 · real emulator captures</em>

</div>

<details>
<summary>All v0.2.0 demo clips</summary>

- [CRT startup](docs/assets/demo-v020/crt.gif) — From the CRT sweep to the live Bash prompt.
- [50-command picker](docs/assets/demo-v020/command-picker.gif) — Browse with DATA and insert without running the command.
- [Pad character grid](docs/assets/demo-v020/char-grid.gif) — Open the latched 4×4 grid with SHIFT + PAD BANK.
- [SampleCHECK menu](docs/assets/demo-v020/samplecheck.gif) — Open the on-device diagnostics with SHIFT + SAMPLE.
- [Keys and knobs](docs/assets/demo-v020/controls.gif) — Watch live button states and control movements on the LCD.
- [LCD test](docs/assets/demo-v020/lcd.gif) — Cycle solid colors and the grayscale test pattern.
- [USB information](docs/assets/demo-v020/usb.gif) — Inspect the virtual device and host views separately.
- [Tab at the prompt](docs/assets/demo-v020/tab-check.gif) — Complete a command with NOTE REPEAT.
- [Pad test](docs/assets/demo-v020/pad-test.gif) — See the pad state, velocity and hit count.
- [Report to SD](docs/assets/demo-v020/save-report.gif) — Capture a combined diagnostic TXT from SampleCHECK.
- [LCD themes](docs/assets/demo-v020/themes.gif) — Switch display palettes with TAP TEMPO.
- [Pad and panel effects](docs/assets/demo-v020/pad-lights.gif) — Cycle LED modes with SAMPLE SELECT.

</details>

<details>
<summary>Four original v0.1.12 shell demos</summary>

Real LCD captures: process monitor, scrollback, vi and Bash reverse search.

<p align="center">
  <img src="docs/assets/demo/top.gif" width="320" alt="The live top process monitor in the white-on-black theme">
  <img src="docs/assets/demo/scrollback.gif" width="320" alt="Scrolling through terminal output with the MPC fader in the green phosphor theme">
</p>

<p align="center"><code>top</code> (White on black) · Fader scrollback (Green phosphor)</p>

<p align="center">
  <img src="docs/assets/demo/vi.gif" width="320" alt="Typing in vi from SampleTERM in the black-on-white theme">
  <img src="docs/assets/demo/history-search.gif" width="320" alt="Bash reverse search: repeat Ctrl+R to cycle through matching commands in the black-on-white theme">
</p>

<p align="center">Typing in <code>vi</code> · Repeated <code>Ctrl+R</code> cycles through Bash history (Black on white)</p>

</details>

## SampleCHECK

Hold **SHIFT** and tap **SAMPLE**. Check why a computer is not seeing the MPC over USB, whether a card has mounted read/write, or whether a pad or audio input is responding. If you can launch from SD and the source files are still readable, use Bash to copy important files to a writable card without relying on a computer connection.

In SampleCHECK, **SHIFT+B3** saves a single report covering all eight areas. **SHIFT+B2** saves the LCD as a JPEG. Review exported names and network details before sharing.

[Open the SampleCHECK manual](docs/USER-MANUAL.md#samplecheck)

## Controls

This table describes the v0.2.0 build.

| Control | What it does |
|---|---|
| Pads / PAD BANK | Type letters, numbers and symbols across three banks |
| NOTE REPEAT / SEQ / KNOB FX | Tab / `/` / `-` in any bank |
| ERASE / SHIFT+PAD BANK | Backspace with repeat / open a selectable pad map |
| SHIFT+SAMPLE | Open SampleCHECK: system, storage, pads, controls, LCD, audio, network and USB |
| SAMPLE / DATA / PLAY | Browse 50 presets, insert without Enter, then run when ready |
| Fader / K1 / TAP TEMPO | Scroll through output, resize the font and change the screen theme |
| B1 / B2 / B3 | Help, version info and the power menu |
| SAMPLE SELECT | Cycle six pad/panel/fader effects, then Off |
| SHIFT+STOP / exit | Return to the stock interface |
| SHIFT+B1 / SHIFT+B2 | Export terminal text or a SampleCHECK report / save a JPEG to SD |
| SHIFT+B3 in SampleCHECK | Dump all eight diagnostics and extra details to a single TXT |
| Rear POWER / B3 | Open the same power menu from Bash when a dedicated rear power event is available; B3 remains the fallback |

[Full control map and gallery](docs/USER-MANUAL.md)

<!-- YT-WIDGET:START -->
## Latest videos

[OSCILLUNE on YouTube](https://www.youtube.com/@oscillune)

<table><tr>
<td align="center"><a href="https://www.youtube.com/watch?v=WHD6Q6r-1NM"><img src="https://i.ytimg.com/vi/WHD6Q6r-1NM/hqdefault.jpg" alt="" width="180"><br><sub>MPC Sample Firmware Mod: ArpeggiGator Mutator Goes WILD</sub></a></td>
<td align="center"><a href="https://www.youtube.com/watch?v=PHN8SQx8KAM"><img src="https://i.ytimg.com/vi/PHN8SQx8KAM/hqdefault.jpg" alt="" width="180"><br><sub>I Typed Linux Commands on Drum Pads | SampleTERM MOD for AKAI MPC Sample</sub></a></td>
<td align="center"><a href="https://www.youtube.com/watch?v=n2_qzu91D9s"><img src="https://i.ytimg.com/vi/n2_qzu91D9s/hqdefault.jpg" alt="" width="180"><br><sub>AKAI MPC Sample MOD: Linux Terminal with Root Access | SampleTERM</sub></a></td>
</tr></table>
<!-- YT-WIDGET:END -->

## Also by OSCILLUNE: ArpeggiGator

<div align="center">

<a href="https://oscillune.github.io/ArpeggiGator/"><img src="docs/assets/arpeggigator-banner.webp" width="360" alt="ArpeggiGator by OSCILLUNE"></a>

Nine musical engines for the AKAI MPC Sample, from arpeggios to generative melodies.

[ArpeggiGator project website ↗](https://oscillune.github.io/ArpeggiGator/) · [User Manual ↗](https://oscillune.github.io/ArpeggiGator/user-manual.html)

</div>

## Download

[SD-card ZIP, source archives and SHA-256](docs/DOWNLOADS.md) · [Release history](https://github.com/OSCILLUNE/SampleTERM/releases)

[Contributor orientation](BOARDING.md) · [GPL-3.0-or-later](LICENSE) · [Third-party notices](docs/THIRD-PARTY.md) · [ArpeggiGator](https://github.com/OSCILLUNE/ArpeggiGator)
