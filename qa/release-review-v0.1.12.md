# v0.1.12 release review

- The independent review found no critical or high-severity issue in the application code. It verified the package and corresponding Debian sources, reported four passing host test groups and reproduced the ARM64 executable byte for byte. It did not repeat the emulator or physical runs.
- The release-stage issue it flagged was source/tag alignment, not an executable defect. The final draft uses a tag and matching source archive; the QA-verified SD ZIP is unchanged.
- The current web entry uses a separate illustrated cover and a genuine v0.1.12 LCD capture from the exact package running in 1.4.0.8 QA. The capture shows root Bash, the RAM home, tmpfs at /run and an active SampleTERM service. The browser layout was reviewed at desktop and mobile widths.
- Prior QA and one owner-reported physical smoke test are recorded separately. Physical USB remains unverified. A root shell is not a sandbox: commands run by the user can make permanent changes.
- Remaining minor UI observations (export toast overlapping the command picker, optional dead-code cleanup) are not changes to this build. The release and Pages remain private/unpublished until the owner explicitly approves public access.
