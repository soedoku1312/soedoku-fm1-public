# SOEDOKU DEV 0.25.1 — HUB COMPATIBILITY

Experimental prerelease for the M-VAVE FM-1.

## Changes
- Dedicated firmware identity: FM-1_76332501.
- Updated startup and About screen version labels.
- Firmware Hub metadata and ownership verification.
- Existing synthesis, effects, sequencer and storage retained.
- Existing Felucca update loader retained.

## Validation
- All 38 host regression checks passed.
- Target compilation passed.
- Package CRC and application integrity checks passed.
- OTA loader and packaged first 16 KiB unchanged from 0.25.
- Installation and return via stock V15 reported successful by the maker.

## Known limitations
- High CPU load can still cause display glitches.
- Only 512 bytes of static RAM headroom remain.
- Physical compatibility with both flash variants is not independently verified.
- Installation from additional custom firmwares is not yet documented.
- The maker declares redistribution rights for the inherited ER-99 cymbal samples under GPL-3.0. Original recording provenance has not been independently confirmed.

## Installation
Make a verified full-flash backup before installing.
Use Download Mode and Flash Firmware.
Do not select Flash Bootloader.

## Licensing
GPL-3.0-only derived firmware.
See LICENSE, LICENSING.md and LICENSES for upstream notices.

Independent firmware, not affiliated with M-VAVE.

DEV 0.26 performance changes are not included.
