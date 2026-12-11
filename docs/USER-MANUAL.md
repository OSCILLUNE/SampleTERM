# SampleTERM user manual

[Home](../README.md) · [Downloads](DOWNLOADS.md) · [Release history](https://github.com/OSCILLUNE/SampleTERM/releases)

> This manual documents the **v0.2.0 release**. For the older build, use the [v0.1.12 manual](https://github.com/OSCILLUNE/SampleTERM/blob/v0.1.12/docs/USER-MANUAL.md).

## Supported setup

SampleTERM targets AKAI MPC Sample firmware **1.4.0.8** via the stock **Developer Mode** loader. The v0.2.0 SD build passed QA in a 1.4.0.8 virtual MPC Sample and was approved by the owner on their physical unit. Firmware 1.3.0.12 is not supported. The protections in the loader are intentional. The pads are the supported input method; QEMU USB keyboard tests do not establish physical USB keyboard support.

**Before installing:** back up SD card contents, projects and samples. Full root permissions are not a sandbox: a command can permanently alter system or project files. Use at your own risk.

## Install, launch, exit

1. Use the SD package for your firmware and version, and verify its SHA-256 against the matching checksum. Choose the matching package on the [Downloads page](DOWNLOADS.md).
2. Extract the ZIP. On a backed-up card, move any existing autorun launcher out of its active path. Do not merge this package into another mod’s autorun. Copy the extracted `autorun.sh` and `terminal-ram/` to the **root** of the SD card, next to each other.
3. Safely unmount the card from the computer. On the MPC, use **SHIFT + PAD 8** to open MIDI Configuration, select **Dev Enhancements (Beta)** with DATA, and confirm the warning. Enable **Developer Mode** within that menu. See [Akai’s Developer Mode FAQ](https://support.akaipro.com/en/support/solutions/articles/69000885361-mpc-sample-1-4-dev-enhancements-beta-frequently-asked-questions).
4. Insert the card. Accept the script prompt only if it matches the package you intend to run. When SampleTERM starts, confirm the version with **B2**.
5. Type `exit` and press **PLAY**, or press **SHIFT+STOP**, to return to the stock interface. **B3** opens the shutdown confirmation; **STOP** cancels and **PLAY** powers off from the confirmation screen. Use a normal shutdown before removing the card. Turn off Developer Mode when you no longer need it. If you want to return to stock for the whole session, shut down normally, remove or restore the SD card, then start the MPC again.

### Uninstall from the SD card

Shut down the MPC, then mount the card on a computer. Move only SampleTERM’s active root `autorun.sh` and `terminal-ram/` out of the card root; remove its optional key guide if desired. Restore your previous autorun from the backup if you want to use another mod. Leave project/sample folders and `SampleTERM/log/` and `SampleTERM/screen/` alone unless you intentionally want to remove those exports. Safely eject the card before reinserting it.

## Controls at a glance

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

### Display & menus

| Control | Action |
|---|---|
| K1 | Change the text size. |
| TAP TEMPO | Cycle through nine LCD themes. |
| SAMPLE SELECT | Cycle rainbow, pastel, comet, starfield, campfire, SampleTERM scroll, then off. |
| B1 | Open the 11-page help. B1 or STOP closes it. |
| B2 | Show version information. |
| B3 | Open the shutdown confirmation. STOP cancels; PLAY shuts down. |
| SHIFT+STOP | Return to the stock MPC interface. |

### Diagnostics & exports

| Control | Action |
|---|---|
| SHIFT+SAMPLE | Open SampleCHECK, or go back from the key tester. |
| SHIFT+B1 | Save terminal text or the current diagnostic report to SD. |
| SHIFT+B2 | Save an LCD screenshot (JPEG) to SD. |
| SHIFT+B3 (in SampleCHECK) | Save all eight diagnostics and extra system details in one TXT file. |

### Keyboard banks

Press **PAD BANK** to cycle through A, B and C. The matching indicator lights up. Each pad below shows its normal character first and its **SHIFT** character second.

| Pad | Bank A · A–P | Bank B · Q–Z and symbols | Bank C · digits and punctuation |
|---:|:---:|:---:|:---:|
| 1 | <code>&#97;</code> → <code>&#65;</code> | <code>&#113;</code> → <code>&#81;</code> | <code>&#49;</code> → <code>&#33;</code> |
| 2 | <code>&#98;</code> → <code>&#66;</code> | <code>&#114;</code> → <code>&#82;</code> | <code>&#50;</code> → <code>&#64;</code> |
| 3 | <code>&#99;</code> → <code>&#67;</code> | <code>&#115;</code> → <code>&#83;</code> | <code>&#51;</code> → <code>&#35;</code> |
| 4 | <code>&#100;</code> → <code>&#68;</code> | <code>&#116;</code> → <code>&#84;</code> | <code>&#52;</code> → <code>&#36;</code> |
| 5 | <code>&#101;</code> → <code>&#69;</code> | <code>&#117;</code> → <code>&#85;</code> | <code>&#53;</code> → <code>&#37;</code> |
| 6 | <code>&#102;</code> → <code>&#70;</code> | <code>&#118;</code> → <code>&#86;</code> | <code>&#54;</code> → <code>&#94;</code> |
| 7 | <code>&#103;</code> → <code>&#71;</code> | <code>&#119;</code> → <code>&#87;</code> | <code>&#55;</code> → <code>&#38;</code> |
| 8 | <code>&#104;</code> → <code>&#72;</code> | <code>&#120;</code> → <code>&#88;</code> | <code>&#56;</code> → <code>&#42;</code> |
| 9 | <code>&#105;</code> → <code>&#73;</code> | <code>&#121;</code> → <code>&#89;</code> | <code>&#57;</code> → <code>&#40;</code> |
| 10 | <code>&#106;</code> → <code>&#74;</code> | <code>&#122;</code> → <code>&#90;</code> | <code>&#48;</code> → <code>&#41;</code> |
| 11 | <code>&#107;</code> → <code>&#75;</code> | <code>&#91;</code> → <code>&#123;</code> | <code>&#45;</code> → <code>&#124;</code> |
| 12 | <code>&#108;</code> → <code>&#76;</code> | <code>&#93;</code> → <code>&#125;</code> | <code>&#43;</code> → <code>&#95;</code> |
| 13 | <code>&#109;</code> → <code>&#77;</code> | <code>&#39;</code> → <code>&#34;</code> | <code>&#44;</code> → <code>&#60;</code> |
| 14 | <code>&#110;</code> → <code>&#78;</code> | <code>&#92;</code> → <code>&#124;</code> | <code>&#46;</code> → <code>&#62;</code> |
| 15 | <code>&#111;</code> → <code>&#79;</code> | <code>&#96;</code> → <code>&#126;</code> | <code>&#47;</code> → <code>&#63;</code> |
| 16 | <code>&#112;</code> → <code>&#80;</code> | <code>&#61;</code> → <code>&#43;</code> | <code>&#59;</code> → <code>&#58;</code> |

[Open the visual 4×4 pad map](https://oscillune.github.io/SampleTERM/user-manual.html#keyboard-banks).

The top bar shows the DATA character and the session SD card status: `SD:RW` (read/write), `SD:RO` (read-only), or `SD:--` (the original session card mount cannot be verified).

### Fast typing

**NOTE REPEAT** sends Tab to the active program. At the Bash prompt, Tab completes commands and paths; a second tap can show multiple matches. It never sends Enter. **SEQ** types `/` and **KNOB FX** types `-` no matter which bank is active. These three shortcuts do not enter text while the SAMPLE picker or an overlay is open.

**ERASE** deletes once on press, waits about 600 ms, then repeats about every 65 ms until release. It does not repeat inside a picker.

Press **SHIFT+PAD BANK** once. The 4×4 map stays open after you release SHIFT. Tap any pad to insert exactly the character shown and close the map. Hold SHIFT while choosing for the alternate layer. The map does not change the active bank or send Enter; **STOP** cancels without sending a space; **PLAY** also closes the map without typing.

### Pad and panel lighting

[Watch the pad and panel light effects on a virtual MPC Sample](assets/demo-v020/pad-lights.gif).

Rainbow keeps the panel dim; Pastel follows the nearby pads: red on REC, green on PLAY and white on STOP for neutral or cool shades. Comet snakes horizontally and then vertically with a trail on both grids (the button pattern is transposed). The lower transport LEDs echo the same trail in two fixed columns. Starfield adds blue, mint and gold pad twinkles. Campfire uses the red recording indicators only as lights, keeps PLAY/STOP dark, and leaves faint upper embers. SAMPLE and TERM drive pink and white panel chases, respectively, and the transport lamps play an off-beat pattern. The fader light follows each animation. Off clears every animated LED, including the fader light. The A/B/C status lamp stays active. The owner verified that the physical indicators follow the bank. While showing a white effect, hold SHIFT and press SAMPLE SELECT to switch the white die or use the single-color-only fallback. This setting is session-local; no behavior of transport keys is changed.

## SampleCHECK

[Watch the SampleCHECK menu on a virtual MPC Sample](assets/demo-v020/samplecheck.gif).

**SHIFT+SAMPLE** opens the diagnostics menu. Unshifted **SAMPLE** still opens the Bash command picker. Turn **DATA** to browse; press **PLAY** or **DATA** to open. **STOP** moves back one level, except in **KEYS / KNOB TEST**, where STOP itself is tested. Press **SHIFT+SAMPLE** to go back from that screen. **SHIFT+STOP** still exits to stock. The diagnostics never type into Bash.

| Test | What to check |
|---|---|
| SYSTEM INFO | Firmware/build, uptime, load, RAM used, Linux kernel/architecture and OS identification. |
| PAD TEST | Held pad highlights on the LCD. Cells show last velocity and hit count. An asterisk marks a same-pad re-strike within 80 ms, not a diagnosis of a faulty pad. B1 resets. |
| KEYS / KNOB TEST | Press all 24 front buttons, including DATA push and STOP; move DATA, K1–K3, MAIN VOL and the fader. Buttons are red while held and stay blue after release. From left: FADER, MAIN, K1, K2, K3 and DATA. REC GAIN is not reported as a digital knob; adjust it during the rear line input test. The fader follows its physical position, knobs show pointers, and the rim notches on the DATA encoder spin with each turn. The last event/value appears at the bottom. |
| LCD TEST | Full-screen white, black, red, green, blue and grayscale. Turn DATA to browse, or press DATA or PLAY for the next frame; B1 hides or restores the high-contrast guide. STOP exits even on the black screen. |
| AUDIO TEST | PLAY: quiet left-then-right test tone. Choose the source with B1: built-in Mic (default), rear line stereo, L or R. B2 records two seconds to RAM and replays quietly. The test temporarily selects the analog input and restores the original route before playback or on cancellation. Use headphones; MAIN VOL has no effect. Adjust REC GAIN for rear line input. USB audio capture is not offered. STOP silences and goes back. |
| NETWORK DIAGNOSTICS | B1 changes page and DATA scrolls. Pages show interfaces/link and known IPv4 assignment, routes/DNS, TCP listeners and bound UDP sockets, running network daemons, and hosts. On ACTIVE TESTS, choose a gateway or 8.8.8.8 ping/traceroute with B2, run with PLAY or DATA, cancel with B3. The DHCP offer test sends Discovery only on a single eligible connected interface without IPv4. It reports an offer; it does not request, configure or renew a lease. No packets are sent merely by opening the menu. |
| STORAGE INFO | B1, DATA or PLAY switches between internal storage (/, /data, /boot) and microSD. Views show usage, filesystem and RO/RW status, plus the SD mount name. An unmounted /boot or /data is labeled as such. No writes or repair. |
| USB INFO | Host enumeration and root hubs are shown separately from the MPC’s peripheral controller (UDC), negotiated speed, driver, and configured gadget functions when exposed. On a PC-to-MPC cable, compare DEVICE/UDC and SPEED, not the host count. No state change is not by itself proof of a faulty port. |

**Rear POWER:** a short tap opens the same confirmation as B3 from the Bash screen, only if SampleTERM can take temporary ownership of a dedicated Linux power-key input. In the key tester it lights red while held and blue once seen. The grab ends on exit. If the input is shared, absent, or busy, B3 remains the fallback and rear POWER retains its normal behavior; do not hold it down as a diagnostic shortcut.

No automatic reports or logs. **SHIFT+B1** saves a UTF-8-compatible text report from any diagnostic screen to SampleTERM/log/; NETWORK DIAGNOSTICS includes all local pages and existing probe results without starting another probe. **SHIFT+B2** saves a 320 × 240 JPEG of any diagnostic screen to the SD card, including a clean LCD test when the guide is hidden. **SHIFT+B3** anywhere in SampleCHECK writes SampleTERM/log/diagnostic-all-*.txt: all eight sections, test results retained during the session, CPU/memory details and additional USB metadata. This does not start probes or capture audio. Review exports before sharing: network diagnostics can include private addresses and host names.

Network diagnostics do not read or export credentials. View the connection password in the stock **Developer Mode** panel when needed. A wildcard socket is bound on all local addresses in that family; this does not prove access through a firewall or from the Internet. “Unknown” is used where the address assignment method cannot be established.

At launch, the two-second CRT animation reveals the actual terminal, with a brief blinking SampleTERM mark. The shortcut hint is printed by the shell launcher to the terminal, above the root prompt; clear removes it from the screen. Press any panel button or move a control to skip it. The animation does not alter firmware or delay accepting input.

### Diagnose and recover from the panel

| If you see… | Start here |
|---|---|
| The computer is not seeing the MPC over USB | In **USB INFO**, compare DEVICE/UDC and SPEED with the cable disconnected and connected. If the link comes up but remote access still fails, look at interfaces, IP addresses, routes and listeners under **NETWORK DIAGNOSTICS**. |
| The microSD is missing, full or unexpectedly read-only | Check the LCD mount indicator and the microSD page under **STORAGE INFO**. Note the mount name and remaining space before copying or exporting anything. If the card is reinserted and the indicator still reads SD:--, shut down normally and start again with the card seated. |
| A pad, button or knob responds intermittently | Watch held/released state, velocity, hit count and the last event in **PAD TEST** or **KEYS / KNOB TEST**. Compare repeated presses and save a JPEG of the result. |
| One channel is quiet, or an input seems silent | Use headphones for the L/R test, then replay a two-second capture from the built-in mic or rear line input. Try the rear L and R choices separately when checking a cable or source. |
| The stock interface is hard to use but the developer loader still starts | Use **SYSTEM INFO** and the internal **STORAGE INFO** view to establish what is readable and mounted. If your files are readable, use Bash to copy what you need onto a verified writable SD card. Inspect paths and free space first; keep the existing originals. |
| A problem is difficult to reproduce | Reproduce it once, save a screen with **SHIFT+B2**, then save the complete report with **SHIFT+B3**. Use both files to compare sessions or give someone else a concise picture of the issue. |

## Using Bash

### Insert a command safely

[Watch the command picker on a virtual MPC Sample](assets/demo-v020/command-picker.gif).

Press **SAMPLE**, turn **DATA** to browse A–Z, and press **DATA** to insert the selection at the Bash cursor. This closes the picker and restores the previous DATA character. **STOP** still inserts a space while browsing; **PLAY** while the picker is open only closes it. Once closed, check the **whole** command line before pressing **PLAY** to run it. Some presets are templates or interactive programs, not complete one-shot commands.

A few read-only examples to get started:

```sh
whoami
uname -a
systemctl --no-pager list-units
```

### Display and exports

[Watch the LCD theme sequence on a virtual MPC Sample](assets/demo-v020/themes.gif).

K1 adjusts between normal, compact and narrow text. TAP TEMPO cycles light-on-dark, dark-on-light, amber, green, ice, violet, Rose Grid, Solar Sand and Ocean LCD. Theme and command history are session-local. After `clear`, the prompt returns to the top but old output is still reachable with the fader. Inside SampleTERM, `systemctl` does not open a pager by default.

**SHIFT+B1** saves a diagnostic report in SampleCHECK or the Bash transcript and available scrollback to `SampleTERM/log/`. **SHIFT+B2** saves a 320×240 JPEG to `SampleTERM/screen/`. Exports happen only when requested and use UTC timestamps. Review anything you intend to share; console output can include private material.

## Troubleshooting

- **No launch prompt:** double-check exact firmware, Developer Mode, the card root layout and whether a previous autorun is still active. The app’s B2 version screen is the quick check for which build you actually launched.
- **Terminal seems stuck in an interactive tool:** prefer that tool’s documented exit (e.g. `q` for `less`); **MUTE** sends Ctrl+C if appropriate. **SHIFT+STOP** returns to the stock interface.
- **Old text remains visible:** return the fader to the bottom for the live prompt. Use `clear` on v0.1.11 or later to reset the live view.
- **Export did not appear:** keep the same writable card mounted in the MPC, use the appropriate SHIFT shortcut and look under the paths above.
