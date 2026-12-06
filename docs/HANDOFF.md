# SampleTERM technical handoff

For a short entry point read [BOARDING](../BOARDING.md). This document
describes the **v0.1.11 baseline**, the interfaces future changes must
preserve, and how to verify those changes. The [manual](USER-MANUAL.md)
is the user-facing source for controls.

## Scope and compatibility

SampleTERM temporarily presents a root Bash session on the MPC's LCD.
The control surface provides text input and navigation without a
physical keyboard. The release target is **AKAI MPC Sample firmware
1.4.0.8**, using its user-approved Developer Mode autorun; there is no
supported 1.3.0.12 build. The 1.3 QA panel can be run at local port
`8765` for comparison. An emulator displaying the stock UI is not
proof that the release runs on that firmware. Keep the verified 1.4
package unchanged during any 1.3 assessment. A 1.4 setup in the
original lab commonly uses local port `8766`; take ports from the QA
configuration rather than hard-coding them in the project.

The firmware signature in the launcher is a compatibility gate, not a
general integrity check. Keep its exact metadata and app fingerprint
in reviewed packaging source. Record unsupported models, the literal
firmware build, test entry point, and whether a result was obtained on
physical hardware or in QEMU. Do not infer physical USB host behavior
from QEMU: the guest used an emulated USB HID keyboard, while physical
dongle enumeration has not been demonstrated.

## Code map

| Area | Responsibility |
| --- | --- |
| `src/mpc_console.c` | Main poll loop, control surface and input dispatch, forkpty and Bash launch, SD exports, menu/help, 320×240 LCD composition. Starts from `main()`; follow `accept_midi()`, `draw()` and `export_save()` for the common paths. |
| `src/terminal.c`, `src/terminal.h` | Rendered terminal grid, escape sequence parsing, cursor, character selector and bounded scrollback. `term_feed()` consumes PTY output; `term_view_first()` maps the fader into history. |
| `src/hw.c`, `src/hw.h` | DRM/KMS setup, framebuffer connection, clipped updates and teardown. Keep hardware I/O separate from app rendering. |
| `src/surface.h`, `src/pad_keys.h`, `src/pad_lights.h` | MPC control-surface definitions, three character banks, optional four-mode RGB output. Button and pad MIDI channels differ; the same note number can appear on both. |
| `src/qa_keyboard.h` | Linux evdev USB keyboard discovery and translation. Test emulated and physical input separately. |
| `src/font.h`, `src/stb_encode.c`, JPEG implementation | Bitmap font drawing and JPEG generation. Preserve upstream notices and refer to the repo's dependency provenance. |
| `packaging/` | Voluntary SD entry, RAM staging, runtime checks, child/supervisor, Bash startup, and assembly of a clean distribution. |
| `tests/`, `scripts/` | Portable terminal/unit checks and release tooling. Device or QA checks must use explicitly selected firmware and their own isolated state. |
| `docs/` | Plain-language manual, download page, carefully selected and labelled screenshots, and this technical handoff. |

The render path is `PTY bytes → terminal grid/history → viewport →
XRGB framebuffer → DRM/KMS`. Draw the HUD and temporary overlays
without mutating the grid or moving the cursor in Bash. If the grid
does not match an expected output, determine whether PTY output,
terminal parsing, viewport positioning, or LCD presentation is wrong
before changing more than one layer.

The input path is `MPC raw MIDI / USB evdev → control dispatch →
PTY master → foreground process`. Terminal output is not fed back
into the input path. Physical pad banks and the DATA character picker
are separate from the catalog index. The fader selects an output view,
not Bash history; UP/DOWN and Ctrl+R are input to Bash instead. Ruby,
Python, or other scripting packages are **not** required on the MPC
to run the release.

## Lifecycle and write boundaries

1. The stock Developer Mode runner invokes the SD entry point. It
   checks root, confirms that `/run` is tmpfs, checks the exact
   firmware version and stock application fingerprint, and requires
   DRM and PTY devices. It also refuses observed persistent
   journaling configurations or competing syslog daemons.
2. It creates a private, fresh runtime directory in `/run`, stages
   the runtime and checks `SHA256SUMS`. Bash, its library and
   launchers are loaded from that copy. The supervisor is a transient
   systemd unit; do not install real services, patch authentication,
   change mount flags, or place anything on the internal system disk.
3. The supervisor verifies and stops the factory `ac50.service`, then
   launches the console as a transient unit. The console acquires
   the display, creates a PTY and starts an interactive Bash under
   the same verified UID 0. No profile or rc is read; the prompt is
   `#`, HOME and TMPDIR point to RAM, and Bash history has no on-disk
   file. The shell's `SYSTEMD_PAGER=cat` default is session-local.
4. Close with `exit` or SHIFT+STOP. The app releases input and
   display state and blacks its pad LEDs on a best-effort basis.
   The supervisor stops the console unit, restarts stock `ac50`
   if it had taken over, and removes its staging tree. B3 uses a
   separate confirmation flow for normal system power-off. Treat
   re-entry, cleanup on signals, and failure recovery as real tests,
   not assumptions.
5. SHIFT+B1 (TXT) and SHIFT+B2 (JPG) are deliberate exceptions to
   the no-persistent-write design. They create bounded exports in
   `SampleTERM/log/` and `SampleTERM/screen/` on the original SD,
   with UTC timestamps, collision avoidance, and no symlink
   following. The exporter checks mount identity and only targets
   the original device. It does not silently export on exit. Exports
   may contain secrets; diagnostics and exports are not release assets.

**Boundary:** this describes the app's own writes, not the effects
of running root commands. Do not promise that starting or shutting
down a Linux device leaves every byte unchanged. Never use device
integrity, a successful boot, or an emulator result as proof that a
user's real filesystem has not changed.

## Presets, clear and pager behavior

- SAMPLE opens a 37-item alphabetic catalog. DATA turns through
  the list and inserts a validated batch at the prompt with no
  newline. Returning from the catalog retains the previous
  letter. The application rejects a catalog insertion if its own
  Bash is not the foreground group. PLAY while the catalog is up
  closes it without sending Enter; PLAY at the prompt is the
  explicit execution input. STOP continues to send a space.
- The accepted catalog text is bounded plain ASCII (letters,
  digits, spaces, hyphens). The QA audit independently checked
  actual PTY input for exact insertions and then ran every item via
  a distinct PLAY/Enter in real Bash. A preset can legitimately
  require operands, wait on stdin, or open a program. An EOF,
  usage error, or deliberate Ctrl+C is not evidence that the
  preset dispatched the wrong text. Fully inspect the edited root
  command before executing it.
- Earlier `clear` failures were a viewport issue: BusyBox sent
  ANSI home plus erase, but old history filled the newly cleared
  live viewport and appeared above the prompt. v0.1.11 separates
  pre-clear history from the live display, resets the viewport
  to live on a full erase, and retains history for the fader.
  Partial erases must not reset live history. The cursor is
  advanced by the actual PTY bytes, not simulated Enter presses.
- Earlier plain `systemctl list-units` paged through `less` in
  QA; the same systemctl process kept running when text was
  sent to the pager. It was not a second invocation or a
  duplicate command generated by SampleTERM. Use
  `systemctl --no-pager list-units` on older versions; the
  current launcher defaults to no pager for systemctl in
  this app only.

## Build and verification

Use the repository's scripts for a reproducible build of the
**AArch64 Linux** console. The baseline uses Zig's C cross compiler,
target `aarch64-linux-musl`, optimized static linking and
`-pthread -lm`. Source changes belong in `src/`; keep exact flags,
dependencies and release content in scripts/source rather than
reconstructing commands from chat or repackaging a QA fixture.
The distribution also requires explicit, auditable Bash and libtinfo
inputs. Do not make a release from unverified dependency binaries
merely because they happen to boot in the lab.

Use a separate workspace for an exact release candidate. Record binary
and archive SHA-256 values, test the ZIP, and ensure the files being
deployed match the tested artifact. Native C tests cover terminal
escape sequences and screen handling, bounded scrollback and fader
endpoints, and pad maps. Device QA additionally exercises:

- Startup on guarded 1.4.0.8, real session UID/EUID, guarded staging,
  and restoration of the stock UI on exit and restart.
- Real PTY I/O, Safe SAMPLE insertion audit, PLAY-only execution,
  STOP/SPACE, DATA picker preservation, CTRL and SHIFT, USB
  editing/reconnect in the emulated device, and common terminal
  commands with no test workload that writes firmware or projects.
- `clear` at each font size, live cursor at the first row, pre-clear
  history still reachable, and no automatic repeats in systemctl.
- Viewport behavior with prompt near both edges, help/color/LED
  changes, and portrait-independent UI captures of the actual LCD.
- Explicit JPG/TXT exports to the expected SD directories, correct
  dimensions and valid decode, no unsolicited files, and no
  overwritten exports. Physical QA is still needed for changes to RGB,
  USB, and card handling.

Retain only a sanitized QA summary in the repo. Use disposable
VM overlays, and never distribute stock images, device identity data,
exports, raw session logs, or test executables from the host.

Before an authorized physical SD handoff, identify the requested card,
verify the old manifest, preserve prior package and non-app content,
stage and read back the new package, verify each checksum, and **safely
unmount**. If unmount fails, say so plainly; don't tell the owner it is
safe to remove the card.

## Publication and media

Use the exact public project name **SampleTERM**, with the repo slug
`OSCILLUNE/SampleTERM`. Keep the README short: what it does,
supported firmware and risk, then navigation to manual, downloads,
and contributor docs. The GitHub Pages design may follow
ArpeggiGator's navigation structure, but use SampleTERM-specific
artwork. Keep the full screenshot set separate from a compact gallery;
label QA captures and do not publish personal command output.

The release page should separate the install archive and its checksums,
source materials required for the exact build, and the change notes.
Do not publish proprietary AKAI firmware or development-machine/data
paths. Treat the first public release as gated by verified third-party
provenance and distribution obligations for Bash, libtinfo, the font,
JPEG encoder and any imported platform code. The repository code
license does not relicense those materials. If corresponding source
is required for a distributed binary, supply what the applicable
license requires for the exact version, not an arbitrary current
upstream tarball.

The existing 16:9 / 9:16 cuts and PowerPoint decks are **drafts**.
They can inform the new edit but must not be deleted or mistaken for
the final film. New captures should show the final buttons and layout
(`SAMPLE`, 6 display themes, 4 pad-RGB modes, clear and no-pager
behavior). Keep the terminal the visual demonstration and use the
other part of the layout to explain what the mod does: immediate root
Bash, typing with pads, navigation, and exports. **Wait for the owner's
music before editing/cutting to rhythm**. If revisiting PowerPoint,
check embedded movie hashes and playback in the app rather than
claiming that XML autoplay alone guarantees it.

## Public preview v0.1.12

The public source replaces the prototype DRM backend and MIDI parser with independent implementations. The v0.1.11 on-device baseline is not the public binary. See [1.4 QA evidence](../qa/firmware-1.4.0.8-v0.1.12.md), [1.3 negative result](../qa/firmware-1.3.0.12.md), and [license/provenance](THIRD-PARTY.md). The owner reported successful physical operation of v0.1.12 after the exact package was transferred to SD on 6 December 2026. Individual physical test steps were not logged. Keep the 1.4.0.8 guard; the owner dropped 1.3 support from scope.
