# SampleTERM user manual

[Home](../README.md) · [Downloads](DOWNLOADS.md) · [Release history](https://github.com/OSCILLUNE/SampleTERM/releases)

## Supported setup

SampleTERM targets AKAI MPC Sample firmware **1.4.0.8** via the stock **Developer Mode** loader. v0.1.12 passed QA and the device owner reported normal operation on a physical MPC Sample; this is not exhaustive hardware certification. The current package did not load on 1.3.0.12 in emulator QA. The protections in the loader are intentional. The pads are the supported input method; QEMU USB keyboard tests do not establish physical USB keyboard support.

**Before installing:** back up SD card contents, projects and samples. Full root permissions are not a sandbox: a command can permanently alter system or project files. Use at your own risk.

## Install, launch, exit

1. Download the SD package for your firmware and verify its SHA-256 against the published release checksum.
2. Extract the ZIP. On a backed-up card, move any existing autorun launcher out of its active path. Do not merge this package into another mod’s autorun. Copy the extracted `autorun.sh` and `terminal-ram/` to the **root** of the SD card, next to each other.
3. Safely unmount the card from the computer. On the MPC, use **SHIFT + PAD 8** to open MIDI Configuration, select **Dev Enhancements (Beta)** with DATA, and confirm the warning. Enable **Developer Mode** within that menu. See [Akai’s Developer Mode FAQ](https://support.akaipro.com/en/support/solutions/articles/69000885361-mpc-sample-1-4-dev-enhancements-beta-frequently-asked-questions).
4. Insert the card. Accept the script prompt only if it matches the package you intend to run. When SampleTERM starts, confirm the version with **B2**.
5. Type `exit` and press **PLAY**, or press **SHIFT+STOP**, to return to the stock interface. **B3** opens the shutdown confirmation; **STOP** confirms and **PLAY** cancels. Use a normal shutdown before removing the card. Turn off Developer Mode when you no longer need it.

### Uninstall from the SD card

Shut down the MPC, then mount the card on a computer. Move only SampleTERM’s active root `autorun.sh` and `terminal-ram/` out of the card root; remove its optional key guide if desired. Restore your previous autorun from the backup if you want to use another mod. Leave project/sample folders and `SampleTERM/log/` and `SampleTERM/screen/` alone unless you intentionally want to remove those exports. Safely eject the card before reinserting it.

## Controls at a glance

| Control | Action |
|---|---|
| PAD BANK, pads 1–16 | Cycle A/B/C; type from the selected bank |
| DATA | Turn to choose a character; press to insert it |
| SHIFT / PAD FX | Hold for uppercase or alternate symbols / hold for Ctrl combinations |
| STOP / PLAY / ERASE | Space / Enter / Backspace |
| MINUS / PLUS | Cursor left / right |
| CHOP / LOOP | Up / down; Bash command history at the prompt |
| MUTE / 16 LEVELS | Ctrl+C / Ctrl+R |
| SAMPLE | Open or cancel the alphabetical command picker |
| Fader | Bottom: live terminal. Move up for output history |
| K1 / TAP TEMPO | Text size / cycle six screen themes |
| SAMPLE SELECT | Cycle rainbow, pastel, comet or off for pad LEDs |
| B1 / B2 / B3 | On-device help / version / power menu |
| SHIFT+B1 / SHIFT+B2 | Export terminal text to SD / save LCD JPEG to SD |

### Keyboard banks

The rows below run from pads 1 to 16. The active bank and DATA character are shown in the top bar.

```text
A        a b c d  e f g h  i j k l  m n o p
A SHIFT  A B C D  E F G H  I J K L  M N O P
B        q r s t  u v w x  y z [ ]  ' \ ` =
B SHIFT  Q R S T  U V W X  Y Z { }  " | ~ +
C        1 2 3 4  5 6 7 8  9 0 - +  , . / ;
C SHIFT  ! @ # $  % ^ & *  ( ) | _  < > ? :
```

### Insert a command safely

Press **SAMPLE**, turn **DATA** to browse A–Z, and press **DATA** to insert the selection at the Bash cursor. This closes the picker and restores the previous DATA character. **STOP** still inserts a space while browsing; **PLAY** while the picker is open only closes it. Once closed, check the **whole** command line before pressing **PLAY** to run it. Some presets are templates or interactive programs, not complete one-shot commands.

A few read-only examples to get started:

```sh
whoami
uname -a
systemctl --no-pager list-units
```

### Display and exports

K1 adjusts between normal, compact and narrow text. TAP TEMPO cycles light-on-dark, dark-on-light, amber, green, ice and violet. Theme and command history are session-local. After `clear`, the prompt returns to the top but old output is still reachable with the fader. Inside SampleTERM, `systemctl` does not open a pager by default.

**SHIFT+B1** saves a transcript and available scrollback to `SampleTERM/log/`. **SHIFT+B2** saves a 320×240 JPEG to `SampleTERM/screen/`. Exports happen only when requested and use UTC timestamps. Review anything you intend to share; console output can include private material.

## Troubleshooting

- **No launch prompt:** double-check exact firmware, Developer Mode, the card root layout and whether a previous autorun is still active.
- **Terminal seems stuck in an interactive tool:** prefer that tool’s documented exit (e.g. `q` for `less`); **MUTE** sends Ctrl+C if appropriate. **SHIFT+STOP** returns to the stock interface.
- **Old text remains visible:** return the fader to the bottom for the live prompt. Use `clear` on v0.1.11 or later to reset the live view.
- **Export did not appear:** keep the same writable card mounted in the MPC, use the appropriate SHIFT shortcut and look under the paths above.
