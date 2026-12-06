# Third-party material

- SampleTERM's original source and documentation are GPL-3.0-or-later. See [LICENSE](../LICENSE).
- The bundled arm64 Debian packages originate from Bash source 5.2.15-2 (binary 5.2.15-2+b13) and ncurses source 6.4-4 (binary libtinfo6 6.4-4). The package script pins the binary package SHA-256 values. The binary release must be accompanied by the exact corresponding Debian source archives, including their Debian packaging and patches, and by the corresponding SampleTERM source snapshot. Copyright notices are in [licenses](../licenses/).
- The Terminus bitmap-derived glyph data remains licensed under OFL 1.1. The stb JPEG writer retains its MIT notice. The build toolchain uses public Linux DRM/ALSA UAPI and Zig/musl; applicable notices are bundled.
- The display backend and MIDI parser in this repository are independent implementations using public interfaces and wire-format facts. Prototype files derived from code without an established redistribution license, and binaries built from those prototypes, are not distributed here.
- The virtual device, AKAI firmware/factory projects, per-user logs, personal media and firmware captures outside SampleTERM itself are not included. SampleTERM is unofficial and not affiliated with Akai Professional or inMusic.
