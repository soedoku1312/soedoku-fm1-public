<p align="center"><img src="docs/soedoku/landing/orbit-tribe.svg" alt="SOEDOKU — ORBIT × TRIBE, DEV 0.25" width="100%"></p>

# @SOEDOKU — ORBIT × TRIBE

**Hardtek. Tribe. Gabber. One pocket-sized machine.**

An independent experimental firmware for the M-VAVE FM-1, built around underground electronic music, sound design and hands-on live performance.

<p align="center"><strong><a href="docs/SOEDOKU-MANUAL-EN.md">FIELD MANUAL / EN</a> · <a href="docs/HANDLEIDING-SOEDOKU.md">NL</a> · <a href="CHANGELOG.md">CHANGELOG</a> · <a href="https://github.com/soedoku1312/soedoku-fm1-public/releases">RELEASES</a></strong></p>

> **DEV 0.25 / Experimental prerelease candidate.** All 38 host regression checks and seven SOEDOKU feature checks passed. This repository contains a clean source snapshot; physical hardware validation and final distribution review are not complete. Not an official M-VAVE release.

[Website source / preview](docs/index.html) · [Report a bug](https://github.com/soedoku1312/soedoku-fm1-public/issues/new?template=bug-report.yml)

## Sound & performance

| SOUND DESIGN | SEQUENCING | LIVE CONTROL |
| :--- | :--- | :--- |
| 47 selectable engine models | 10 tracks × 64 clip slots | Channel & master FX |
| 144 factory presets | 8 factory grooves | 8 momentary performance FX |
| 16 user sound slots | Chord arpeggiator | CPU profiler & IRQ diagnostics |
| Engine / preset browser | Random patterns & single-step undo/redo | True-black parameter UI |

Includes SWARM, PULSE, RING, GABBER, PHASE, RESO and twelve underground models. The models are compact adaptations or original implementations, not the complete ORBIT firmware. Voice and effect resources are shared; not every combination is guaranteed to run within the CPU budget.

## Interface

| SOUND LAB | PERFORMANCE FX |
| :---: | :---: |
| <img src="docs/soedoku/landing/preset-browser.png" width="240" alt="Actual DEV 0.23 preset browser simulator screen"> | <img src="docs/soedoku/landing/performance-fx.png" width="240" alt="Actual DEV 0.23 performance FX simulator screen"> |
| Browse named factory and user sounds, or switch engines. | Hold a white key to engage a temporary master effect. |

*Actual DEV 0.23 simulator captures, palette-optimized for this page. Physical LCD appearance may differ. These controls are retained in DEV 0.25.*

## Get started

1. Read the [English field manual](docs/SOEDOKU-MANUAL-EN.md) or [Dutch manual](docs/HANDLEIDING-SOEDOKU.md).
2. Make and independently verify a full flash backup with M-Flasher.
3. When the experimental release is available, verify the FWSC SHA-256 checksum and install using **Download Mode → Flash Firmware**. Never select Flash Bootloader for this update.
4. Test playback, retention and recovery access. Start at low volume.

**Experimental firmware can cause data loss or brick the device.** Both known flash IDs (0x856014 and 0xB36014) are accepted in source; physical compatibility and recovery are not guaranteed. Do not share full flash backups.

## Development

- **0.25 / Performance profiler:** audio continues under heavy load in one user report; display glitches/reduced refresh remain. Host regression suite passed; physical hardware validation remains open.
- **0.26 / Display scheduling:** display scheduling and input-first redraw work in development; not included in 0.25.

[0.25 release notes](RELEASE-NOTES-0.25.md) · [Hardware checklist](docs/HARDWARE-TEST.md) · [Build guide](BUILDING.md) · [Earlier release notes](docs/archive/RELEASE-NOTES-0.13.md)

## Credits & licence

<p><img src="assets/soedoku-logo-original.webp" width="115" alt="Original SOEDOKU red logo"></p>

Original SOEDOKU artwork and firmware modifications. Derived from [TRIBE](https://github.com/apiel/fm1-tribe) by apiel, [X0X](https://github.com/charlesvestal/fm1-x0x) by Charles Vestal, [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita/Hügelton Instruments, [ORBIT](https://github.com/dspaudio/orbit) contributors, and the GABBERKIX transfer function by Presethead.

[GPL-3.0-only](LICENSE) for derived firmware code; retained third-party notices and separate asset terms apply. See [LICENSING.md](LICENSING.md), [upstream README](UPSTREAM-README.md) and [ORBIT notices](development/ORBIT-UPSTREAM-LICENSING.md). SDK binary provenance and original license have been verified; distribution review remains open. Independent project, not affiliated with M-VAVE.
