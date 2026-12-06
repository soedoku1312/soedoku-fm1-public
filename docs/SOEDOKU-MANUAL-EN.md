# SOEDOKU / FM-1 — FIELD MANUAL

**DEV 0.25 / UNDERGROUND GROOVEBOX / EN**

Manual for DEV 0.25 experimental firmware. Matching firmware source is in this repository. All 38 host regression checks passed. Hardware validation is ongoing. The UI uses true black parameter backgrounds and inactive scatter tiles, neutral outlines and muted red knob rings. Track colours remain distinct. Physical LCD colour rendering is not fully validated.

## 01 / Start here
Make a full flash backup in M-Flasher (.bin + .json) and verify the SHA-256 of the FWSC file. Enter Download Mode and choose Flash Firmware, never Flash Bootloader for this update. Do not interrupt installation. Experimental firmware may cause data loss or brick the device; a backup does not guarantee recovery. Start at low volume. DEV 0.18 increased the boot kick amplitude by 50% (+3.5 dB) and added a sequential chase across the 27 key LEDs.

## 02 / Controls
| Button | Tap | Hold / combination |
| --- | --- | --- |
| HOME | Clips | Pattern Library |
| FX | Channel FX | Master FX |
| ARP | Arpeggiator | Chord ARP |
| SEQ | Steps | Sequencer settings |
| GLO | Global Settings | GLO + SELECT: BPM ±1 |
| SEL | Mixer / engine selection | Preset Browser (450 ms) |
| EDIT / ENV / LFO | Sound, envelope, modulation | OCT −/+ for pages |
| PLAY / REC | Start-stop / record | SAVE followed by REC: capture |

Hold HOME/FX/ARP for approximately 450 ms. Black keys 1–10 select tracks; the eleventh is MUTE (hold it and tap a track key). White keys select steps or clips. In ARP/REC, the entire keyboard plays notes. K1–K4 adjust the four on-screen values.

## 03 / Build a groove
SEL: K4 selects the engine, K1 volume, K2/K3 sends. SEQ: white keys toggle steps. Hold an active step to change values such as pitch, velocity and probability. Hold SEQ for LENGTH, RATE, DIRECTION and SWING. OCT −/+ changes pages. Start at 170 BPM with kick on 1/5/9/13, closed hat on 3/7/11/15 and clap on 5/13. HOME selects clips per track; OCT −/+ selects a bank. Save edits before switching. K4 on HOME: Song Mode OFF/LOOP/ONE SHOT; empty clips end the sequence.

## 04 / Sound lab
144 factory presets for 31 of 47 selectable engine models. Hold SEL to open the browser. K2 switches between FACTORY, USER and ENGINE. K1/PRESETS scrolls; OCT −/+ jumps five rows. ENGINE shows all models; SEL selects an engine and opens FACTORY. Scrolling does not change the sound. Stop playback. Hold a white key to temporarily preview a preset of the same engine; releasing restores the original sound. Tap SEL to load it permanently. HOME closes the menu.

USER has 16 global slots for custom engine parameters and LFO. Press SAVE twice within four seconds to write to the selected slot (may overwrite). Loading and preview require the same engine. Older versions do not recognise these new records. Make a full backup before updating or downgrading. The twelve underground models share four mono instances. 909 sounds support two tracks per sound; a third may show BUSY. With playback stopped, hold SEL and tap EDIT on the mixer to randomise an underground sound. Autosave may preserve changes.

![Engine Browser (DEV 0.23)](soedoku/engines-023.png) ![User bank (DEV 0.23)](soedoku/user-bank-023.png)

## 05 / Effects
Tap FX for Channel FX. Page 1: insert, wet/dry and parameter. Other pages: original engine FX. Volume and send levels are on the SEL mixer; the duplicate send-mix page has been removed. Hold FX for Master FX. OCT −/+ cycles six pages: insert/dirt, DJ filter/compressor, send 1, send 2, compressor detail and Performance FX. On the last page during PLAY, white keys 1–8 engage one temporary master effect while held; release to disengage. Inserts: OFF, overdrive, distortion, fuzz, waveshape, bitcrush, downsample, ring, phaser, tremolo, tube, diode, rectify. Reverb/delay and other time-based effects use the two existing sends. New channel/master inserts reset on restart.

![Performance FX (DEV 0.23)](soedoku/performance-023.png)

## 06 / Chord ARP
Select a melodic track. Tap ARP: K1 mode, K2 rate, K3 gate, K4 range. Hold ARP: K1 chord, K2 inversion, K3 gate, K4 range. Major, minor, sus2, sus4, dim, aug, dom7, maj7, min7, power. A short ARP press always opens MODE/RATE. Selecting a non-OFF chord activates UP if needed, even during playback with keys released. Press PLAY and hold a key (it may also be held before PLAY). The highest key is the root. While the arp is active on a track, its pattern advances silently; releasing the key resumes sequencer playback. STOP and PLAY with the same held key worked in the host test. Chords play sequentially (mono); chord/inversion reset on restart. Capture records played keys, not all generated arpeggio notes.

![Chord ARP (DEV 0.21)](soedoku/chord-021.png)

## 07 / Patterns & save
Hold HOME: Pattern Library. K2 selects USER or FACTORY; K1 slot, black keys track, OCT −/+ bank. USER: SEL loads; press SAVE twice within four seconds to write the current clip to the selected slot. EDIT followed by SEL within four seconds clears eight slots in the selected row of one track. Sound settings remain; cleared slots do not become free for factory import. Stop playback and save edits first. Power loss may leave a row partially cleared.

FACTORY: K3 selects FREEPARTY, TRIBE ROLL, ACID SQUAT, GABBER, HARDTEK, RAGGA TEK, PSY TRIBE or BROKEN TEK. K1 selects a FREE slot; press SEL twice to import six active tracks and four empty tracks. Tempo is a suggestion; slot 1 is reserved. Press SAVE twice outside the library to save everything; SAVE followed by a track key saves the clip; SAVE followed by GLO saves settings. Autosave is on by default, after five seconds of inactivity while stopped, at most once per 30 seconds, with safeguards. Not a substitute for a backup.

![Pattern Library (DEV 0.9)](soedoku/pattern-library.png)

## 08 / Global & diagnostics
K3/OCT −/+ selects Session, Audio, Controls, Display, System, About. K1 selects the row; K2 changes the value. Master FX contains the DJ filter, dirt, sends and compressor; these are no longer duplicated in Global. Display: software Screen Dim 100/75/50/25%. System: CPU, Audio XRUNS, battery. Hold GLO + turn SELECT to change tempo without opening the menu. For rhythm problems, record rates, swing, track lengths, engines, FX, CPU and XRUNS before/after. An increasing XRUN count indicates missed audio deadlines or buffers. Test a simple straight 16-step groove, then enable engines and FX one by one.

## 09 / Hardware testing
See [Hardware test checklist](HARDWARE-TEST.md). Test destructive actions only in disposable clips. Do not share private flash dumps or device IDs. The firmware is based on TRIBE, X0X and Felucca, with ORBIT adaptations and the GABBERKIX shaper. See [LICENSING.md](../LICENSING.md). Independent GPL-3.0-only project, not official M-VAVE firmware.

## 10 / Extra functions (DEV 0.23)
Undo/redo: with playback stopped, hold EDIT and tap OCT −/+. One edit step per current clip/engine, not for flash erasure, engine changes or previous sessions. Hold SEQ and tap EDIT to generate a random pattern, with undo. Named complete projects: locally through tools/soedoku_projects.py using a verified M-Flasher .bin/.json backup; no internal project slots. The script never writes to hardware. CPU: fewer redundant DSP and UI calculations; from 80% measured audio CPU load, display refresh is reduced during playback (thresholds were changed in DEV 0.24). Host benchmarking showed identical audio and limited speed gains; physical CPU drops still require testing.

## 11 / CPU diagnostics (DEV 0.24)
Controls are unchanged from 0.23. The existing mono master is calculated once; both outputs receive the same signal. At high load, the display refreshes less often. AUDIO XRUNS also counts measured overruns of the approximately 11.6 ms audio deadline. Do not compare absolute counts between versions; record the difference within one test. Test the same groove at fixed BPM with FX off, then enable FX one at a time. Record CPU, PEAK, XRUNS before/after and whether USB was connected. Physical performance improvement has not been established.

## 12 / Performance profiler (DEV 0.25)
GLO → SYSTEM: DSP V/M/O shows three percentages of the audio deadline (approximately 11.6 ms): sequencer + voices, mixer + effects, and master/output. The values refer to the busiest measured half-buffer in a window of 32 blocks. IRQ GAPS counts intervals between audio interrupts longer than 1.5 times the nominal period. Flash operations may also increase this count; zero does not rule out other causes. Compare counter readings before/after 60 seconds of playback without saving. Capture a photo of SYSTEM during dropouts. The profiler adds overhead that has not yet been measured on hardware. The 38 host regression checks passed; physical performance validation remains incomplete.
