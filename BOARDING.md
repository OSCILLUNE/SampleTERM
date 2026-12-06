# SampleTERM: start here

**Current code:** v0.1.12 (QA passed; owner-reported physical test). **Behavioral baseline:** v0.1.11, a pad-operated Bash terminal for AKAI MPC Sample.
The supported target is firmware **1.4.0.8** via its Developer Mode
autorun. Do not treat 1.3.0.12 as compatible; support is out of scope. QA and real-device claims
must be tracked separately.

## Read only what you need

| Task | Start with |
| --- | --- |
| Understand what users see | [README](README.md), then [User manual](docs/USER-MANUAL.md) |
| Change input, UI, or output | [Technical handoff](docs/HANDOFF.md#code-map), then the named file in `src/` |
| Build, package, or validate | [Technical handoff](docs/HANDOFF.md#build-and-verification), then `scripts/` and `tests/` |
| Change downloads, site, or screenshots | [Downloads](docs/DOWNLOADS.md) and [technical handoff](docs/HANDOFF.md#publication-and-media) |
| Diagnose startup or shutdown | [Technical handoff](docs/HANDOFF.md#lifecycle-and-write-boundaries) before touching `packaging/` |

## Invariants

1. Keep the firmware guard and the user-approved Developer Mode path intact.
   A different firmware needs its own official loading path and validation;
   do not relax an existing gate to make a test pass.
2. The app stages and runs in verified RAM. SampleTERM's only deliberate
   persistent writes are explicit SD screenshot/session exports. Bash is
   **root, not a sandbox**: commands can still write to persistent storage.
3. The SAMPLE bar inserts plain text only. **DATA does not execute**;
   execution from the prompt needs a separate PLAY/Enter. Do not weaken
   the character validation, foreground-process check, or modal handling.
4. Preserve a safe exit to the stock interface. Keep QA fixtures, images,
   transcripts, credentials, firmware, and private drafts out of releases.
5. For physical SD updates: verify which card is mounted, preserve the
   previous package and exports, verify the new files, then **unmount the
   card before reporting that it can be removed**.

## Current next steps

Use the existing v0.1.11 behavior as the regression baseline. File new
compatibility findings separately from released support. New demo footage
should reflect the final LCD layout; **do not edit or recut the presentation
until the owner supplies music**. Keep the existing PowerPoint drafts.

QA evidence: [firmware 1.3 negative check](qa/firmware-1.3.0.12.md) and [v0.1.12 on firmware 1.4](qa/firmware-1.4.0.8-v0.1.12.md).
