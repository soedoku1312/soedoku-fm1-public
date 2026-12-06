# @SOEDOKU DEV 0.25 — PERFORMANCE PROFILER

**Experimental prerelease.** Not a stable release.

This release adds an engine/mixer/output CPU profiler and an IRQ gap counter, with smaller DSP optimizations. Includes 144 factory presets, 47 selectable engine models, 16 user presets, 10 tracks, chord arpeggiator, pattern library, random patterns, undo/redo and momentary performance FX. Based on TRIBE and adaptations from ORBIT; not the complete ORBIT firmware.

## Hardware status
One user reported uninterrupted playback with all functions active, but display glitches or reduced refresh under heavy load. This is not a verified fix for all dropouts. The prior 0.24 test reported 93% CPU, 94% peak, zero XRUNs and intermittent audible drops. All 38 host regression checks and seven SOEDOKU-specific feature checks passed, including simulated save/reload and storage recovery. Physical recovery and hardware variants remain unverified. Target compilation and package checks passed; 512 bytes static RAM remain. Source includes regression tests. Firmware remains experimental.

## Installation
Back up full flash using M-Flasher before installing. Use the FWSC with Flash Firmware in Download Mode, not Flash Bootloader. The 0.24→0.25 storage and loader code is unchanged, but preservation on real hardware is not guaranteed. Do not downgrade without a verified backup. No overclock or reduced sample rate.

## Release files
- SOEDOKU-DEV-0.25-EXPERIMENTAL.fwsc
- SOEDOKU-DEV-0.25-SOURCE.zip
- SOEDOKU-DEV-0.25-SHA256.txt
- SOEDOKU-DEV-0.25-LICENSES.zip
- SOEDOKU-MANUAL-v0.25-EN.pdf
- SOEDOKU-MANUAL-v0.25-NL.pdf

Firmware SHA-256: `47c437beccbc9e9a9649d10fc5553e6f93082745e26709af366e72915118d95b`.

[Current Dutch manual](docs/HANDLEIDING-SOEDOKU.md) (use the maintained Markdown for current instructions). [Changelog](CHANGELOG.md). [Hardware test checklist](docs/HARDWARE-TEST.md).

GPL-3.0-only derived firmware, with upstream and third-party notices retained. The three embedded JieLi SDK binaries have been matched byte-for-byte to the official AC79NN_SDK_V1.2.1_2023-12-13 checkout; the original Apache-2.0 license and provenance are in the supplemental license bundle. Distribution review remains open. Independent project, not official M-VAVE firmware.

The matching source snapshot excludes private development history. Verify the SHA-256 manifest before installation.
