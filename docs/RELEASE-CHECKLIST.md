# SampleTERM v0.2.0 release checklist

Local review only. The public release and Pages site must not change before the owner gives the publishing go-ahead.

## Artifacts and sign-off

- [ ] Keep the owner-approved SD build and its SHA-256 as QA reference. If the distribution ZIP is repacked for the corrected quick guide, record the new SHA-256 and prove that every runtime byte is unchanged.
- [ ] Validate ZIP integrity and the embedded runtime SHA256SUMS. Check the SD root layout, firmware gate, clean exit and version shown by B2.
- [ ] Assemble matching assets: **SD ZIP**, **SHA256SUMS**, **exact corresponding SampleTERM source**, and **exact matching Debian Bash/ncurses source**. Publish notices and keep proprietary firmware, QA images/VMs, logs, personal media and credentials out of release artifacts. See [Third-party material](THIRD-PARTY.md).
- [ ] Review the film, new banner and actual v0.2.0 captures; disclose emulator footage where used. Preserve readable captions and avoid showing real user paths, exports or network details.
- [ ] Review [changelog](../CHANGELOG.md), [manual](USER-MANUAL.md), [downloads](DOWNLOADS.md) and Pages together. Confirm the QR anchor `#samplecheck` and matching beginner steps for firmware 1.4.0.8.

## After approval only

Use the private release handoff to switch download URLs only after the release and its verified assets are public. The checked-in candidate never links to an unpublished ZIP.

- [ ] Create the signed-off version/tag from the exact distributed source; publish the matching ZIP, checksums and source assets before changing any public download button.
- [ ] Flip README, manual links, Downloads and Pages from candidate/public v0.1.12 state to released v0.2.0. Keep a versioned v0.1.12 link for existing installs. Avoid announcing a release before the public SD ZIP and SHA link work.
- [ ] Scan with the on-device QR or open the exact public URL. Verify Pages on mobile and desktop, GIF playback, public assets and links without GitHub login. Download and hash the published ZIP independently.
- [ ] Publish the approved video separately, then link it from README and Pages and check the widget against its direct YouTube URL. Keep ArpeggiGator untouched.
