# Hardware test checklist / DEV 0.25

Status: all 38 host regression checks and seven SOEDOKU feature checks passed; physical validation remains pending. Start with a verified full-flash backup. Use disposable clips for destructive tests, low master volume and the existing bootloader.

- [ ] Reproduce CPU drops on the same groove at fixed BPM, FX off then on individually; measure CPU/PEAK and XRUN delta over 60 seconds; repeat without USB. XRUN detection changed in 0.24.
- [ ] Engine Browser, 16 user slots, temporary preview restore, one-step undo/redo, random pattern generator and momentary master performance FX.
- [ ] Repeat identical groove with CPU/XRUN readings before/after; check high-load screen refresh and actual audio timing.
- [ ] Preset Browser: names, scrolling, explicit load, audition, empty bank, stop guard; check consolidated Global and FX pages.
- [ ] Dark industrial parameter readability at all dim levels; verify selection and track colours during playback; compare Channel FX and mixer with the same simulator page; check black panel interiors, subdued red knob rings, actual About version and dim level.
- [ ] Boot: logo fade, louder gabber cue, master at zero, 27-note LED chase.
- [ ] 909 RS / CP / CH separately and on two tracks; new controls.
- [ ] All remaining engines, presets, parameters; BUSY/voice limits.
- [ ] Straight 16-step groove at fixed BPM; test GLO + SELECT during playback; record CPU and XRUN counter before/after.
- [ ] Mixed track rates, swing, longer patterns; then FX and heavier engines.
- [ ] Chord ARP: directions, chords, inversion, release, recording/capture; populated clip, key held before PLAY, stop/restart, sequencer resumes on release.
- [ ] Short/long HOME, FX, ARP; Global groups, display.
- [ ] Channel/master FX, send reverb/delay, scatter, bypass.
- [ ] Factory grooves to unused slot; occupied slot refusal.
- [ ] Pattern Library load/save/copy; Clear Row confirmation and unrelated tracks intact.
- [ ] Autosave, manual save, cold reboot and pattern retention.
- [ ] 30–60 minute jam; note any missed buffers, silent tracks or crashes.
- [ ] M-Flasher Download Mode and new full backup; verify hashes.

Record firmware version, flash ID, steps to reproduce, expected/actual result and CPU/XRUN readings. Do not publish device identifiers or flash dumps. Do not deliberately interrupt writes on the only device. Full hardware recovery and both flash variants still require validation.


## DEV 0.25 performance validation

- [ ] Repeat the same simple and high-load grooves for 60 seconds; record CPU, PEAK, DSP V/M/O, XRUN and IRQ GAPS deltas. Compare with sends and inserts off.
- [ ] Check menu response and display tearing during playback; report any audio dropouts.
- [ ] Confirm save/reload and recovery on physical hardware (host regression and simulated save/reload passed). Both flash variants remain unverified on physical hardware.

Known limitation: heavy load can reduce display refresh or cause visible glitches; uninterrupted audio in one test does not establish a general fix.
