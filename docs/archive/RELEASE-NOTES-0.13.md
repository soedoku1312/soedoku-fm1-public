# @SOEDOKU FM1 — v0.13-experimental

**Gabber Edition · Private release candidate — not yet published.**

Based on FM1-TRIBE, with 108 custom sound presets, six additional engine types (SWARM, PULSE, RING, GABBER, PHASE, RESO), eight factory grooves, Pattern Library, Clear Row, optional autosave, software screen dimming, Master FX and a red pixel interface. DEV 0.13 replaces the startup cue with an original 0.84-second synthesized gabber kick with reverb. The bootloader, storage layout, flash driver and update loader are unchanged from DEV 0.12 according to the accompanying development notes.

## Installation and safety

Experimental firmware for the M-VAVE FM-1. Both known flash IDs are accepted in source; physical compatibility is not guaranteed. Verify a full flash backup and recovery access first. Use M-Flasher in Download Mode and do not replace the bootloader as part of this test. Never publish personal flash backups.

Host tests and build checks are documented in the source archive; physical CPU load, real update/restore and the full upstream/browser test suite remain unverified. Only 688 bytes of static RAM remain in the recorded build. Row clearing is not atomic under power loss; new engines are not backwards compatible with earlier firmware. Do not describe this release as stable or brick-proof.

## Candidate binary

`SOEDOKU-ORBIT-TRIBE-DEV-0.13-EXPERIMENTAL.fwsc` (610109 bytes)

SHA-256: `4390e99281da2f38c5faea61ae39e1a72e364cb9200bbda8c2c45c9deb96339d`

The candidate is not attached to a GitHub release. Public release requires complete corresponding source, retained notices, owner permission for logo artwork and verification of vendor binary redistribution terms.
