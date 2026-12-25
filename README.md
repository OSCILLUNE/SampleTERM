<div align="center">

<a href="https://oscillune.github.io/"><img src="docs/assets/oscillune-home.svg" alt="OSCILLUNE · Studio home" width="172" height="32"></a>

<img src="https://raw.githubusercontent.com/OSCILLUNE/SampleTERM/main/docs/assets/sampleterm-banner.webp" alt="SampleTERM and SampleCHECK by OSCILLUNE: the original MPC and terminal artwork with the blue SampleCHECK scanner mascot facing inward" width="760">

# SampleTERM

**A pad-operated Linux terminal and on-device diagnostics for the AKAI MPC Sample.**

`BASH AS ROOT` · `PAD KEYBOARD` · `50 COMMAND PRESETS` · `SD EXPORTS`

**Latest public build: [v0.2.0](https://github.com/OSCILLUNE/SampleTERM/releases/tag/v0.2.0)** · **Firmware 1.4.0.8** · Official Developer Mode

[User manual](https://oscillune.github.io/SampleTERM/user-manual.html) · [Project site](https://oscillune.github.io/SampleTERM/) · [Public SD-card ZIP v0.2.0](https://github.com/OSCILLUNE/SampleTERM/releases/download/v0.2.0/SampleTERM-v0.2.0.zip) · [Changelog](CHANGELOG.md)

[Install](#installation) · [Watch demos](#interface) · [SampleCHECK](#samplecheck) · [Controls](#controls) · [Keyboard banks](#keyboard-banks) · [Download](#download)

**Support SampleTERM:** [Ko-fi](https://ko-fi.com/oscillune) · [GitHub Sponsors](https://github.com/sponsors/OSCILLUNE)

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

Firmware **1.3.0.12** is not supported. The owner tested the pre-release SD build on physical MPC Sample. The public build replaces one preset with the BusyBox-compatible `ip link`; this final package was verified in the 1.4.0.8 emulator.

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

<a name="samplecheck"></a>

<h2>Meet <img src="docs/assets/samplecheck-wordmark.svg" height="22" alt="SampleCHECK">.</h2>

Hold **SHIFT** and tap **SAMPLE**. Check why a computer is not seeing the MPC over USB, whether a card has mounted read/write, or whether a pad or audio input is responding. If you can launch from SD and the source files are still readable, use Bash to copy important files to a writable card without relying on a computer connection.

In SampleCHECK, **SHIFT+B3** saves a single report covering all eight areas. **SHIFT+B2** saves the LCD as a JPEG. Review exported names and network details before sharing.

<div align="center">

<a href="docs/assets/demo-v020/controls.gif"><img src="docs/assets/demo-v020/controls.gif" alt="Live button presses and knob movement in SampleCHECK" width="300"></a>
<a href="docs/assets/demo-v020/save-report.gif"><img src="docs/assets/demo-v020/save-report.gif" alt="SampleCHECK saves a complete diagnostic report to the SD card" width="300"></a>

<em>SampleCHECK: test the physical controls · export the full report (emulator captures).</em>

</div>

[Open the SampleCHECK manual](docs/USER-MANUAL.md#samplecheck)

## Controls

These controls apply in Bash unless noted. SampleCHECK and open menus have their own controls.

### Typing & editing

| Control | Action |
|---|---|
| PAD BANK | Cycle through the A/B/C character banks. |
| Pads 1–16 | Type the character shown in the active bank. |
| DATA | Turn to choose a character; press to insert it. |
| SHIFT | Hold for uppercase letters or alternate symbols. |
| PAD FX | Hold for Ctrl combinations. |
| STOP | Insert a space in Bash. |
| PLAY | Send Enter in Bash. |
| ERASE | Delete the previous character; hold to repeat. |
| NOTE REPEAT | Send Tab for Bash completion. |
| SEQ | Type `/` in any bank, without SHIFT. |
| KNOB FX | Type `-` in any bank, without SHIFT. |
| SHIFT+PAD BANK | Open the 4×4 character picker. Tap a pad to insert; STOP cancels. |

### Navigation & commands

| Control | Action |
|---|---|
| MINUS (-) | Move the cursor left. |
| PLUS (+) | Move the cursor right. |
| CHOP | Move up; at the Bash prompt, recall an older command. |
| LOOP | Move down; at the Bash prompt, recall a newer command. |
| MUTE | Send Ctrl+C. |
| 16 LEVELS | Send Ctrl+R to search Bash history. |
| Fader | Move up to scroll through output. Bottom returns to live output. |
| SAMPLE | Open or close the 50-command picker, including `cd ~` and `cd -`. |

<div align="center">

<a href="docs/assets/demo-v020/pad-lights.gif"><img src="docs/assets/demo-v020/pad-lights.gif" alt="Pads, panel buttons and fader lighting in a pastel sweep" width="432"></a>

<em>SAMPLE SELECT cycles effects for the pads, panel buttons and fader LED.</em>

</div>

### Display & menus

| Control | Action |
|---|---|
| K1 | Change the text size. |
| TAP TEMPO | Cycle through nine LCD themes. |
| SAMPLE SELECT | Cycle rainbow, pastel, comet, starfield, campfire, SampleTERM scroll, then off. |
| B1 | Open the 11-page help. B1 or STOP closes it. |
| B2 | Show version information. |
| B3 | Open the shutdown confirmation. STOP cancels; PLAY shuts down. |
| Rear POWER | Opens the same confirmation if the dedicated hardware event is available. |
| SHIFT+STOP | Return to the stock MPC interface. Running `exit` at the Bash prompt also returns to stock. |

<div align="center">

<a href="docs/assets/demo-v020/themes.gif"><img src="docs/assets/demo-v020/themes.gif" alt="Cycling LCD themes with TAP TEMPO" width="300"></a>
<a href="docs/assets/demo-v020/tab-check.gif"><img src="docs/assets/demo-v020/tab-check.gif" alt="NOTE REPEAT sends Tab to complete a Bash command" width="300"></a>

<em>TAP TEMPO changes the LCD theme · NOTE REPEAT completes a Bash command.</em>

</div>

### Diagnostics & exports

| Control | Action |
|---|---|
| SHIFT+SAMPLE | Open SampleCHECK, or go back from the key tester. |
| SHIFT+B1 | Save terminal text or the current diagnostic report to SD. |
| SHIFT+B2 | Save an LCD screenshot (JPEG) to SD. |
| SHIFT+B3 (in SampleCHECK) | Save all eight diagnostics and extra system details in one TXT file. |

## Keyboard banks

Tap **PAD BANK** to switch between A, B and C. Hold **SHIFT** to use the alternate row. Each cell below lists four pads in ascending order; on the MPC the bottom row is 1–4 and the top row is 13–16.

| Bank | Pads 1–4 | Pads 5–8 | Pads 9–12 | Pads 13–16 |
|---|---|---|---|---|
| A | <code>&#97;&nbsp;&#98;&nbsp;&#99;&nbsp;&#100;</code> | <code>&#101;&nbsp;&#102;&nbsp;&#103;&nbsp;&#104;</code> | <code>&#105;&nbsp;&#106;&nbsp;&#107;&nbsp;&#108;</code> | <code>&#109;&nbsp;&#110;&nbsp;&#111;&nbsp;&#112;</code> |
| A + SHIFT | <code>&#65;&nbsp;&#66;&nbsp;&#67;&nbsp;&#68;</code> | <code>&#69;&nbsp;&#70;&nbsp;&#71;&nbsp;&#72;</code> | <code>&#73;&nbsp;&#74;&nbsp;&#75;&nbsp;&#76;</code> | <code>&#77;&nbsp;&#78;&nbsp;&#79;&nbsp;&#80;</code> |
| B | <code>&#113;&nbsp;&#114;&nbsp;&#115;&nbsp;&#116;</code> | <code>&#117;&nbsp;&#118;&nbsp;&#119;&nbsp;&#120;</code> | <code>&#121;&nbsp;&#122;&nbsp;&#91;&nbsp;&#93;</code> | <code>&#39;&nbsp;&#92;&nbsp;&#96;&nbsp;&#61;</code> |
| B + SHIFT | <code>&#81;&nbsp;&#82;&nbsp;&#83;&nbsp;&#84;</code> | <code>&#85;&nbsp;&#86;&nbsp;&#87;&nbsp;&#88;</code> | <code>&#89;&nbsp;&#90;&nbsp;&#123;&nbsp;&#125;</code> | <code>&#34;&nbsp;&#124;&nbsp;&#126;&nbsp;&#43;</code> |
| C | <code>&#49;&nbsp;&#50;&nbsp;&#51;&nbsp;&#52;</code> | <code>&#53;&nbsp;&#54;&nbsp;&#55;&nbsp;&#56;</code> | <code>&#57;&nbsp;&#48;&nbsp;&#45;&nbsp;&#43;</code> | <code>&#44;&nbsp;&#46;&nbsp;&#47;&nbsp;&#59;</code> |
| C + SHIFT | <code>&#33;&nbsp;&#64;&nbsp;&#35;&nbsp;&#36;</code> | <code>&#37;&nbsp;&#94;&nbsp;&#38;&nbsp;&#42;</code> | <code>&#40;&nbsp;&#41;&nbsp;&#124;&nbsp;&#95;</code> | <code>&#60;&nbsp;&#62;&nbsp;&#63;&nbsp;&#58;</code> |

For example, Pad 1 types `a`, `q` or `1` depending on the bank. Hold SHIFT for `A`, `Q` or `!`.

<div align="center">

<a href="docs/assets/demo-v020/char-grid.gif"><img src="docs/assets/demo-v020/char-grid.gif" alt="The 4×4 character picker opened with SHIFT and PAD BANK" width="300"></a>

<em>SHIFT + PAD BANK opens the character picker. Tap a pad to insert the character.</em>

</div>

[Full control reference](docs/USER-MANUAL.md#controls-at-a-glance) · [Visual 4×4 pad map](https://oscillune.github.io/SampleTERM/user-manual.html#keyboard-banks)

<!-- YT-WIDGET:START -->
## Latest videos

[OSCILLUNE on YouTube](https://www.youtube.com/@oscillune)

<table><tr>
<td align="center"><a href="https://www.youtube.com/watch?v=shFWLUikibo"><img src="https://i.ytimg.com/vi/shFWLUikibo/hqdefault.jpg" alt="" width="180"><br><sub>EMUPLER! A Mod that turns an AKAI MPC SAMPLE into a PSX/SEGA/Nintendo game console!</sub></a></td>
<td align="center"><a href="https://www.youtube.com/watch?v=WyD1-zcimxU"><img src="https://i.ytimg.com/vi/WyD1-zcimxU/hqdefault.jpg" alt="" width="180"><br><sub>Play Retro Games on Your AKAI MPC Sample with a Mod! | EMUPLER - PSX, SEGA, Nintendo Emulator</sub></a></td>
<td align="center"><a href="https://www.youtube.com/watch?v=yvymUBuT83M"><img src="https://i.ytimg.com/vi/yvymUBuT83M/hqdefault.jpg" alt="" width="180"><br><sub>Now You can play RETRO GAMES on an MPC Sample! | EMUPLER Firmware Mod - PSX, SEGA, Nintendo Emulator</sub></a></td>
</tr></table>
<!-- YT-WIDGET:END -->

## Also by OSCILLUNE

<table align="center">
<tr>
<td align="center" width="50%"><a href="https://oscillune.github.io/ArpeggiGator/"><img src="https://raw.githubusercontent.com/OSCILLUNE/ArpeggiGator/main/assets/readme-user-banner.webp" height="180" alt="ArpeggiGator"></a></td>
<td align="center" width="50%"><a href="https://oscillune.github.io/emupler/"><img src="https://raw.githubusercontent.com/OSCILLUNE/emupler/main/media/emupler-catalog-cover.png" height="180" alt="EMUPLER"></a></td>
</tr>
<tr>
<td align="center">Nine musical engines for the AKAI MPC Sample, from arpeggios to generative melodies.</td>
<td align="center">Retro game launcher and media tools for the AKAI MPC Sample. Load ROMs directly from your SD card.</td>
</tr>
<tr>
<td align="center"><a href="https://oscillune.github.io/ArpeggiGator/">Website ↗</a></td>
<td align="center"><a href="https://oscillune.github.io/emupler/">Website ↗</a></td>
</tr>
<tr>
<td align="center"><a href="https://github.com/OSCILLUNE/ArpeggiGator">GitHub ↗</a></td>
<td align="center"><a href="https://github.com/OSCILLUNE/emupler">GitHub ↗</a></td>
</tr>
</table>

<table align="center">
<tr>
<td align="center" width="50%"><a href="https://github.com/OSCILLUNE/atb#readme"><img src="https://raw.githubusercontent.com/OSCILLUNE/atb/main/docs/atb-splash-3x.png" height="180" alt="Antonio the Bouncer"></a></td>
<td align="center" width="50%"><a href="https://github.com/OSCILLUNE/hit-speed#readme"><img src="https://raw.githubusercontent.com/OSCILLUNE/hit-speed/main/media/hit-speed-cover.jpeg" height="180" alt="HIT SPEED"></a></td>
</tr>
<tr>
<td align="center">One SD card. Pick which installed mod starts on your AKAI MPC Sample, or return to the original interface.</td>
<td align="center">An original PlayStation homebrew arcade racer with five courses, four drivers and an original soundtrack.</td>
</tr>
<tr>
<td align="center"><a href="https://github.com/OSCILLUNE/atb/releases/tag/v0.1.0">Downloads ↗</a></td>
<td align="center"><a href="https://github.com/OSCILLUNE/hit-speed/blob/main/DOWNLOADS.md">Downloads ↗</a></td>
</tr>
<tr>
<td align="center"><a href="https://github.com/OSCILLUNE/atb">GitHub ↗</a></td>
<td align="center"><a href="https://github.com/OSCILLUNE/hit-speed">GitHub ↗</a></td>
</tr>
</table>

## Download

[SD-card ZIP, source archives and SHA-256](docs/DOWNLOADS.md) · [Release history](https://github.com/OSCILLUNE/SampleTERM/releases)

[Contributor orientation](BOARDING.md) · [GPL-3.0-or-later](LICENSE) · [Third-party notices](docs/THIRD-PARTY.md) · [ArpeggiGator](https://github.com/OSCILLUNE/ArpeggiGator) · [EMUPLER](https://github.com/OSCILLUNE/emupler)
