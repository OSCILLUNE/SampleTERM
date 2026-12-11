# SampleTERM v0.2.0 — local release candidate

- Unit tests and the ARM64 build passed. Exact ZIP SHA-256:
  `44832c10bbf2fb5ed030b1ecd6388a8c06edbe8bcf32f12c2ae8ab215011223f`.
- On the isolated 1.4.0.8 VM, the exact SD ZIP started the terminal service.
  171 Pastel samples showed the two REC lamps in sync, with REC and PLAY
  never active together. 155 Comet samples showed each pair in sync through
  the two-axis run. All four lamps reached full level in both modes.
- The owner confirmed physical RGB response at the fader in v0.1.100;
  that mapping is unchanged. The visual timing of the new modes awaits
  inspection on the physical MPC Sample at the time of this capture. The owner later approved the SD build after their hardware review.
- SD:-- does not distinguish an absent card from an inserted card that has
  not been mounted. The build does not remount automatically.

The separately prepared distribution ZIP includes a packaging-only quick-guide correction. Runtime binaries and the rest of the payload were verified byte-for-byte against the card build.
