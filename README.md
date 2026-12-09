<div align="center">

<a href="https://oscillune.github.io/"><img src="docs/assets/oscillune-home.svg" alt="OSCILLUNE · Studio home" width="172" height="32"></a>

<img src="docs/assets/sampleterm-banner.webp" alt="SampleTERM by OSCILLUNE: root Bash on the AKAI MPC Sample" width="520">

# SampleTERM

**A Linux terminal on the AKAI MPC Sample. Type with the pads.**

`BASH AS ROOT` · `PAD KEYBOARD` · `37 COMMAND PRESETS` · `SD EXPORTS`

**Current build: [v0.1.12](https://github.com/OSCILLUNE/SampleTERM/releases/tag/v0.1.12)** · **Firmware 1.4.0.8** · Official Developer Mode

[User manual](docs/USER-MANUAL.md) · [Project site](https://oscillune.github.io/SampleTERM/) · [SD-card ZIP](https://github.com/OSCILLUNE/SampleTERM/releases/download/v0.1.12/SampleTERM-v0.1.12.zip)

[Install](#installation) · [Interface](#interface) · [Controls](#controls) · [Download](#download)

**Support SampleTERM:** [Ko-fi](https://ko-fi.com/arpeggigator) · [GitHub Sponsors](https://github.com/sponsors/OSCILLUNE)

</div>

---

## ⚠️ Root access — use at your own risk

SampleTERM opens a real **root shell**. Commands you run can change files on the MPC. Back up your SD card, projects and samples first. The mod itself runs from RAM and writes logs or screenshots to SD only when you request an export. It does not flash firmware.

## What it is

SampleTERM is an unofficial OSCILLUNE mod. Use the pads and DATA encoder to run interactive Bash on the sampler’s own LCD, with no external keyboard required.

## Installation

On **1.4.0.8**, use the official Developer Mode loader and a backed-up SD card. Move the previous active autorun aside before copying the contents of the SampleTERM ZIP. Start with the [installation and rollback instructions](docs/USER-MANUAL.md#install-launch-exit).

Firmware **1.3.0.12** is not supported. The v0.1.12 package passed emulator QA and an owner-reported physical test on 1.4.0.8. Physical USB keyboard operation has not been established.

## Interface

<div align="center">

<img src="docs/assets/hero-session.png" alt="SampleTERM v0.1.12 running a real Bash session on the MPC Sample emulator LCD, showing command output" width="640">

<em>SampleTERM v0.1.12 · actual 320 × 240 QA LCD capture</em>

</div>

### SampleTERM in action

Real LCD captures from the SampleTERM v0.1.12 QA emulator, shown in built-in display themes.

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

## Controls

| Control | What it does |
|---|---|
| Pads / PAD BANK | Type letters, numbers and symbols across three banks |
| SAMPLE / DATA / PLAY | Browse 37 presets, insert without Enter, then run when ready |
| Fader / K1 / TAP TEMPO | Scroll through output, resize the font and change the screen theme |
| B1 / B2 / B3 | Help, version info and the power menu |
| SHIFT+B1 / SHIFT+B2 | Export terminal text or a JPEG to SD on demand |

[Full control map and gallery](docs/USER-MANUAL.md)

<!-- YT-WIDGET:START -->
## Latest videos

[OSCILLUNE on YouTube](https://www.youtube.com/@oscillune)

<table><tr>
<td align="center"><a href="https://www.youtube.com/watch?v=PHN8SQx8KAM"><img src="https://i.ytimg.com/vi/PHN8SQx8KAM/hqdefault.jpg" alt="" width="180"><br><sub>I Typed Linux Commands on Drum Pads | SampleTERM MOD for AKAI MPC Sample</sub></a></td>
<td align="center"><a href="https://www.youtube.com/watch?v=n2_qzu91D9s"><img src="https://i.ytimg.com/vi/n2_qzu91D9s/hqdefault.jpg" alt="" width="180"><br><sub>AKAI MPC Sample MOD: Linux Terminal with Root Access | SampleTERM</sub></a></td>
<td align="center"><a href="https://www.youtube.com/watch?v=T52krsVKHVw"><img src="https://i.ytimg.com/vi/T52krsVKHVw/hqdefault.jpg" alt="" width="180"><br><sub>T-Rex Chases ArpeggiGator! | AKAI MPC Sample Mod for Firmware 1.3 &amp; 1.4</sub></a></td>
</tr></table>
<!-- YT-WIDGET:END -->

## Also by OSCILLUNE: ArpeggiGator

<div align="center">

<a href="https://github.com/OSCILLUNE/ArpeggiGator#readme"><img src="docs/assets/arpeggigator-banner.webp" width="360" alt="ArpeggiGator by OSCILLUNE"></a>

Nine musical engines for the AKAI MPC Sample, from arpeggios to generative melodies.

[ArpeggiGator README ↗](https://github.com/OSCILLUNE/ArpeggiGator#readme) · [Project site and manual ↗](https://oscillune.github.io/ArpeggiGator/)

</div>

## Download

[SD-card ZIP, source archives and SHA-256](docs/DOWNLOADS.md) · [Release notes](https://github.com/OSCILLUNE/SampleTERM/releases)

[Contributor orientation](BOARDING.md) · [GPL-3.0-or-later](LICENSE) · [Third-party notices](docs/THIRD-PARTY.md)
