# Changelog

All versions listed here are experimental development snapshots, not separately published GitHub releases. The entries are reconstructed from the project development archives and describe the changes introduced at the time. Hardware compatibility is not guaranteed.

## v0.25.1 — Hub compatibility
- Dedicated firmware identity FM-1_76332501.
- Updated version labels and Firmware Hub metadata.
- All 38 host regression checks and package checks passed.
- Loader, storage and audio engine code unchanged.
- Stock V15 round-trip reported successful.

## v0.25 — Performance profiler
- Reduce redundant render clears, unbound-track mixer work, repeated LFO glide math and duplicate output conversion; specialize active send loops.
- GLO / SYSTEM: DSP V/M/O reports sequencer/voices, mixer/FX and master/output shares of the audio deadline in the busiest measured half of the preceding 32-half window. IRQ GAPS counts interrupt intervals over 1.5x nominal; not a definitive dropout counter.
- Target compilation and package checks passed, loader and packaged first 16 KiB identical to 0.24. 512 bytes static RAM remain. All 47 engine hashes and mixed groove hashes matched in host comparisons before target-only profiler instrumentation. Final directed rerun timed out after FX/clock; legacy suite unresolved. Hardware timing and profiler overhead not verified. Storage and flash driver unchanged.

## v0.24 — CPU diagnostic / dual-mono master
- Process the existing mono mix once in the master, then duplicate output. Compressor, limiter and volume smoothing retained.
- While playing, reduce display refresh at 75% and 90% audio load/recent peak; input and LEDs remain active.
- XRUNS counts measured render deadline overruns as well as observed DMA half changes, once per ISR.
- Target build and package checks passed. Host stereo/dual-mono equality over 2,096,288 samples per channel, identical mixed-groove hashes and directed FX/clock, ARP, 909, underground and storage tests. Host timings variable; physical dropouts not yet resolved or validated. 548 bytes static RAM headroom. Loader, packaged first 16 KiB, storage and flash driver unchanged.

## v0.23 — Sound & Performance
- Engine browser alongside factory and user banks; sixteen persistent user sound slots; temporary same-engine preview that restores the prior sound on key release.
- One-step stopped-clip undo/redo, random pattern generator, dedicated momentary master performance FX page.
- Named complete-project archiving via a local verified full-flash snapshot tool; no on-device project slots.
- Reduced redundant DSP divisions, phase wrapping, inactive send/LFO work, buffer clearing and indicator CRC checks; adaptive display refresh under CPU pressure.
- Adds user-patch log records within existing flash geometry. Older versions do not recognize these records; back up before downgrading. Host tests and package checks passed, physical CPU and full regression suite pending.

## v0.22 — Preset Browser & Menu Cleanup
- Hold SEL to browse the current engine's named presets; K1/PRESETS scroll, OCT skips five rows. Tap SEL to load while stopped; white keys audition the loaded sound. Browsing itself does not change clip parameters. No temporary preview/undo yet.
- Six Global groups. Master effect controls consolidated on Master FX, track volume and sends on the mixer; removed redundant compressor threshold on send pages. Existing useful performance shortcuts remain.
- Host tests loaded all 144 bank entries, verified 16 engines without bank presets, playback guard and audition. FX, clock and Chord ARP tests passed. Target compiled and package verified; loader and packaged first 16 KiB unchanged from 0.21. Physical validation and full regression suite pending.

## v0.21 — True Black UI
- Following a physical-device photo showing bright blue-grey tiles, parameter panels and inactive scatter tiles now use actual RGB565 black (0x0000), with neutral outlines, subdued red arcs and small active accents.
- Target/host builds and package CRC checks passed. Static RAM 564 bytes free; loader and packaged first 16 KiB identical to 0.20. No changes to LCD driver, audio, storage or flash code. Physical display result and full regression suite still unverified.

## v0.20 — ARP & Dark UI Fix
- Short ARP always opens Mode/Rate; hold ARP opens Chord ARP. Clear stale sequencer configuration on entry.
- Held roots are tracked before PLAY and across transport stops. While a live arp has held notes, sequencer steps on that track advance silently and resume upon release.
- Non-OFF chord selection can activate UP during playback with keys released.
- On-screen knob rings use subdued grey-red instead of the selected track colour. Hardware LED controls are unchanged.
- Target compilation, package CRCs, 5088 chord cases and new transport/filled-clip regression, FX/clock and boot tests passed. Static RAM headroom 564 bytes. Exact reported hardware behaviour and full regression suite remain unverified.

## v0.19 — Dark Industrial
- Matte charcoal parameter panels with angular corner accents, neutral value text, segmented bars and restrained track-colour accents.
- Shared styling across parameter screens, mixer knobs, Channel/Master FX, ARP, sequencer settings and Global.
- Only UI rendering and version strings changed from 0.18. Target and host builds, package CRCs, FX/clock, chord and boot-audio tests passed. Static RAM headroom 564 bytes. Physical display/CPU validation and full regression suite pending.

## v0.18 — Domino Boot
- Startup gabber kick gain increased to 1.5x (+3.52 dB) with existing output limiter and master-volume scaling.
- Read physical master ADC before starting audio; zero on timeout when master is assigned to volume.
- All 27 note LEDs chase from F3 to G5, one at a time; original red logo fade remains. Existing LED scanner, bootloader, storage and flash driver unchanged.
- Updated splash and About version labels. New Dutch SOEDOKU field manual.
- Target compilation and package checks passed; host boot cue, chord, FX/clock, 909 and underground tests passed. Longer regression run timed out; physical ADC/LED behaviour and CPU deadlines remain unverified.

## v0.17 — UI & Chord ARP
- Unified red/black pixel UI across clips, sequencer, mixer and sound parameters; track colours retained.
- Hold ARP for chord arpeggiation: ten chord types, inversions, gate and octave range; uses the existing direction and rate.
- Highest held key is the root; generated notes are monophonic, not polyphonic chords. Chord/inversion settings reset on reboot.

## v0.16 — FX & Global
- Tap HOME for clips; hold HOME for Pattern Library. Tap FX for Channel FX; hold FX for Master FX. Removed double-click shortcuts.
- Twelve active insert effects plus OFF, per channel and master, with wet/dry and parameter controls. Existing engine FX, scatter and shared sends retained. New inserts are volatile.
- Global reorganized into eight icon groups, including About and System with audio XRUN diagnostics. Hold GLO and turn SELECT to adjust BPM.
- Preserved fractional tick phase on live tempo changes; actual hardware timing still requires testing.

## v0.15 — Underground Edition
- Twelve new compact models: HOOVER, DIRTY303, TRIBEKIK, GROWL, RAVESTAB, PSY FM, METAL, GLITCH, SIREN, DUBCHORD, FOLD, DIRTYTOM. Four shared mono instances.
- Sixteen controls per new model; 36 additional custom presets, 144 total. Randomize a new model with SEL + EDIT while stopped.
- Grit, Wfold, Crush and Feedbk added to SWARM, PULSE, RING, GABBER, PHASE and RESO.

## v0.14 — 909 Fix
- Second 909 kit instance, two tracks per drum voice; third allocation still refused. User-reported silent RS, CP and CH motivated the fix.
- Eight additional controls: RS Decay/Noise/Reson, CP Spread/Burst/TailMix, CH Start/Edge.
- Host tests passed; the exact reported hardware failure has not been independently reproduced.

## v0.13 — Gabber Edition
- Replaced the startup FM chime with an original 0.84-second synthesized gabber kick and reverb tail. Respects master volume/mute.
- Retained red logo fade, 108 custom presets, eight factory grooves and existing storage layout.
- Prepared documentation, credits and release staging.

## v0.12 — Clear Row
- Pattern Library: select a row, press EDIT, then SEL to clear eight clips on the selected track.
- Four-second confirmation, playback and battery guards; preserves sound settings and other rows/tracks.
- Clearing is not atomic across power loss and does not reclaim recorded slots for factory imports.

## v0.11 — Factory Grooves
- Eight six-track factory grooves: Freeparty, Tribe Roll, Acid Squat, Gabber, Hardtek, Ragga Tek, Psy Tribe and Broken Tek.
- Optional autosave (default on), five-second idle delay while stopped, minimum 30 seconds between writes, battery guards.
- Four software screen-dim levels (100/75/50/25%).
- Moved Master FX shortcut from double HOME to double FX. Long HOME still opens the library.

## v0.10 — Tekno Engine Pack
- Added GABBER, PHASE and RESO engines (IDs 33–35), two mono instances each.
- Thirty new presets, bringing the custom bank to 108.
- GABBERKIX-derived asymmetric shaper; original compact phase-warp and additive percussion voices. Not full ports of the external firmware engines.

## v0.9 — Pattern Library
- Long HOME opens the library; four banks of 16 existing clip slots per track.
- Track and slot selection, loading, copying and double-SAVE confirmation; guards against discarding unsaved edits.
- Uses existing storage records; not a full-project snapshot manager.

## v0.8 — Master FX
- Dedicated three-page master effects screen; originally opened with double HOME.
- Added PULSE (ORBIT adaptation) and RING (original ring modulation), two mono instances each.
- Twenty new presets, 78 total.

## v0.7 — Red Pixel Edition
- Original red SOEDOKU logo fade-in, FM-game startup chime and red/black pixel UI.
- Animated meters, sequencer follow and song progress feedback.
- Twenty-four extra presets, 58 total; tube saturation, diode distortion, rectify and live Master Dirt.

## v0.6 — Monkey Edition
- Original retro pixel-art monkey boot animation (later replaced).
- Corrected KICK P instance table indexing that could leave ACID voices unavailable.
- Second SWARM instance, 12 additional presets (34 total).

## v0.5 — Update integrity
- Pre-erase firmware CRC verification and second-pass per-sector fingerprints.
- Exact success acknowledgement required; persistent OTA recovery record retained after failure.
- Musical app unchanged from 0.4. More USB read traffic; physical timing and M-Flasher path not verified.

## v0.4 — Stability
- Narrowed OTA record cleanup to the intended sector and added read/erase/readback checks.
- Fixed undefined signed shift in fastmath and SWARM block-size-dependent modulation.
- No new engines or storage format changes.

## v0.3 — SWARM
- First ORBIT engine adaptation (six detuned oscillators, mono).
- Four adapted ORBIT patches and two original presets (22 total custom-bank entries).
- One SWARM instance at this stage; additional tracks could be silent.

## v0.2 — SOEDOKU preset bank
- @SOEDOKU branding and 16 original hardtek-oriented presets using existing TRIBE engines.
- Hold SEL and turn PRESETS to choose engine-specific patches.

## v0.1 — Dual Flash
- Initial TRIBE patch accepts known JEDEC IDs 0x856014 and 0xB36014, rejects unknown IDs.
- Source-only development milestone; no hardware validation at that stage.

## Release notes
The current build still has tight RAM headroom, per-engine voice limits and incomplete physical hardware validation. New engine IDs are not backwards compatible with older firmware. Keep separate verified backups. Historical shortcuts above are superseded by newer entries. See [hardware test checklist](docs/HARDWARE-TEST.md) for validation scope and [LICENSING.md](LICENSING.md) for attribution.
