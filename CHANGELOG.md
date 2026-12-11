# SampleTERM changelog

## v0.2.0

All changes below are relative to the first public release, [v0.1.12](https://github.com/OSCILLUNE/SampleTERM/releases/tag/v0.1.12). The pre-release SD build was tested by the owner on physical MPC Sample. The public package passed QA on virtual firmware 1.4.0.8.

### SampleCHECK: eight on-device diagnostics

- **System:** firmware/build, uptime, load, RAM, kernel, architecture and OS name.
- **Pads:** see which pad is held, last velocity, hit count and very fast repeat presses. Reset with B1.
- **Keys and knobs:** see held and previously pressed keys in different colors; watch the fader, main knob, K1–K3 and notched DATA encoder move on-screen. The rear POWER key can be tested when it is available as a dedicated event. Adjust the analog REC GAIN knob during the rear line test.
- **LCD:** white, black, red, green, blue and grayscale; optional on-screen instructions and JPEG capture.
- **Audio:** quiet left/right playback; record two seconds from the built-in mic or rear line stereo, L or R, then replay from RAM. Restores the input route; does not create an audio file.
- **Network:** interfaces, link, IPv4 addressing, routes, DNS, listeners, services and hosts. Run gateway or public ping/traceroute on demand. A DHCP offer check detects offers on an eligible link without applying a lease.
- **Storage:** separate internal and microSD views, including mount status, type and free space. Internal view covers /, /data and /boot.
- **USB:** host and peripheral views distinguish attached devices from the MPC’s own USB controller, speed and gadget functions when exposed.

### Bash and controls

- The alphabetical command picker expands from **37 to 50 presets**, including `cd ~` and `cd -`. DATA inserts the selection at the cursor without pressing Enter; PLAY runs the finished command after the picker closes.
- **NOTE REPEAT** sends Tab for completion; **SEQ** types `/`; **KNOB FX** types `-`. No bank switch or SHIFT required.
- Hold **ERASE** for Backspace repeat: about 600 ms to the first repeat, then about 65 ms per repeat.
- **SHIFT+PAD BANK** opens a 4×4 character grid that stays open after SHIFT is released. Pick a pad without changing banks; hold SHIFT for alternate symbols. STOP cancels.
- Physical A/B/C lamps show the active bank. The status bar now reports whether the original session card is mounted read/write, read-only or cannot be verified.
- A Bash welcome line shows SAMPLE and SHIFT+SAMPLE; `clear` removes it from the visible prompt.

### Exports and navigation

- **SHIFT+B1** saves the current diagnostic report, or the Bash transcript and retained scrollback outside SampleCHECK.
- **SHIFT+B2** saves a 320×240 LCD JPEG, including diagnostic screens.
- **SHIFT+B3** in SampleCHECK exports all eight sections and additional system details in one TXT. Exporting does not start a probe or capture audio.
- Read the expanded **11-page Help**, including bank maps, export and safety pages, and the QR link to SampleCHECK.
- **STOP** closes Help, About and the Gator screen. In SampleCHECK, STOP generally goes back; **SHIFT+SAMPLE** backs out of the key tester so STOP can itself be tested.
- **B3** or a supported short rear POWER press opens the power menu from Bash. **STOP** cancels, **PLAY** powers off and DATA selects/confirms. **SHIFT+STOP** still returns to stock.

### Display and lights

- Skippable two-second CRT startup; new Rose Grid, Solar Sand and Ocean LCD themes bring the total to nine.
- SAMPLE SELECT cycles Rainbow, Pastel, Comet, Starfield, Campfire, SampleTERM scroll, then Off. Pastel follows adjacent pads, Comet shares its trail with the surrounding controls, and the RGB fader LED joins the effects.
- Shift+SAMPLE SELECT changes the die used for white or selects the single-color-only fallback. Off stops the effects without hiding the bank indicator.

### Compatibility

- **AKAI MPC Sample firmware 1.4.0.8 only**, through Akai’s official Developer Mode loader. No firmware flash or factory content included. The runtime starts from RAM; commands entered in the root shell can still change persistent data.
- See [Downloads and checksums](docs/DOWNLOADS.md), the [manual](docs/USER-MANUAL.md), and the [candidate QA notes](qa/panel-lights-v0.2.0.md).

The public preset list uses `ip link` in place of `ip -br addr`, which is not supported by the device’s BusyBox build. The list still has 50 presets.

## v0.1.12

[First public beta](https://github.com/OSCILLUNE/SampleTERM/releases/tag/v0.1.12): real Bash as root with a pad keyboard, 37 command presets, built-in Help, LCD themes, RGB effects, and on-demand transcript and screenshot exports.
