# HANDLEIDING SOEDOKU / FM-1

**DEV 0.25 / UNDERGROUND GROOVEBOX / NL**

Dit is de handleiding voor de experimentele DEV 0.25-firmware. De bijbehorende broncode staat in deze repository. Alle 38 host-regressietests zijn geslaagd. Fysieke hardwarevalidatie loopt. De UI gebruikt echte zwarte parametervlakken en inactieve scattertegels, neutrale kaders en gedempte rode draaiknopringen. De kleurweergave op het fysieke LCD moet nog worden bevestigd. Trackkleuren blijven herkenbaar.

## 01 / Start hier
Maak in M-Flasher een volledige flashback-up (.bin + .json) en controleer de SHA-256 van het FWSC-bestand. Kies Download Mode en Flash Firmware, nooit Flash Bootloader voor deze update. Onderbreek de installatie niet. Experimentele firmware kan gegevensverlies of een brick veroorzaken; een back-up garandeert geen herstel. Begin met laag volume. DEV 0.18 verhoogde de bootkick-amplitude met 50% (+3,5 dB) en laat de 27 toets-LED's één voor één oplichten.

## 02 / Bediening
| Knop | Kort | Lang / combinatie |
| --- | --- | --- |
| HOME | Clips | Pattern Library |
| FX | Channel FX | Master FX |
| ARP | Arpeggiator | Chord ARP |
| SEQ | Steps | Sequencerinstellingen |
| GLO | Global Settings | GLO + SELECT: BPM ±1 |
| SEL | Mixer / engine kiezen | Preset Browser (450 ms) |
| EDIT / ENV / LFO | Klank, envelope, modulatie | OCT −/+ voor pagina's |
| PLAY / REC | Start-stop / opnemen | SAVE gevolgd door REC: capture |

HOME/FX/ARP lang: ongeveer 450 ms. Zwarte toetsen 1–10 kiezen tracks, de elfde is MUTE (vasthouden en tracktoets tikken). Witte toetsen zijn steps of clips. Op ARP/REC speelt het hele keyboard noten. K1–K4 sturen de vier schermwaarden.

## 03 / Bouw een groove
SEL: K4 engine, K1 volume, K2/K3 sends. SEQ: witte toetsen toggelen steps. Houd een actieve step vast om waarden zoals pitch, velocity en probability te wijzigen. Houd SEQ vast voor LENGTH, RATE, DIRECTION en SWING. OCT −/+ wisselt pagina. Begin bij 170 BPM met kick op 1/5/9/13, closed hat op 3/7/11/15 en clap op 5/13. HOME kiest clips per track; OCT −/+ kiest een bank. Sla edits op voordat je wisselt. K4 op HOME: Song Mode OFF/LOOP/ONE SHOT; lege clips beëindigen de reeks.

## 04 / Sound lab

144 factory presets voor 31 van 47 klankmodellen. SEL lang opent de browser. K2 wisselt tussen FACTORY, USER en ENGINE. K1/PRESETS bladert, OCT −/+ springt vijf regels. ENGINE toont alle modellen; SEL kiest de engine en opent FACTORY. Scrollen verandert niets. Stop playback. Houd een witte toets ingedrukt voor een tijdelijke preview van een preset van dezelfde engine; loslaten herstelt de klank. SEL laadt definitief. HOME sluit het menu.

USER heeft 16 globale slots voor eigen engineparameters en LFO. SAVE tweemaal binnen vier seconden schrijft naar het geselecteerde slot (kan overschrijven). Laden en preview vereisen dezelfde engine. Oudere versies herkennen deze nieuwe records niet. Maak een volledige back-up vóór update of downgrade. De twaalf undergroundmodellen delen vier mono-instanties. 909-klanken ondersteunen twee tracks per klank; een derde kan BUSY zijn. SEL + EDIT op de mixer, gestopt, randomizet een undergroundklank. Autosave kan veranderingen bewaren.


![Engine Browser (DEV 0.23)](soedoku/engines-023.png) ![User bank (DEV 0.23)](soedoku/user-bank-023.png)

## 05 / Effects
FX kort: Channel FX. Pagina 1: insert, wet/dry en parameter. Overige pagina's: oorspronkelijke engine-FX. Volume en sendniveaus staan op de SEL-mixer; de dubbele sendmixpagina is verwijderd. FX lang: Master FX. OCT −/+ door zes pagina's: insert/dirt, DJ-filter/compressor, send 1, send 2, compressordetail en Performance FX. Op de laatste pagina tijdens PLAY: witte toetsen 1–8 houden één tijdelijk mastereffect actief, loslaten schakelt het uit. Inserts: OFF, overdrive, distortion, fuzz, waveshape, bitcrush, downsample, ring, phaser, tremolo, tube, diode, rectify. Reverb/delay en andere time-based effecten via de twee bestaande sends. Nieuwe channel/master inserts resetten na herstart.

![Performance FX (DEV 0.23)](soedoku/performance-023.png)

## 06 / Chord ARP
Selecteer een melodische track. ARP kort: K1 mode, K2 rate, K3 gate, K4 bereik. ARP lang: K1 akkoord, K2 inversie, K3 gate, K4 bereik. Major, minor, sus2, sus4, dim, aug, dom7, maj7, min7, power. Korte ARP-druk opent altijd MODE/RATE. Kiezen van een niet-OFF akkoord activeert zo nodig UP, ook tijdens playback met toetsen los. Druk PLAY en houd een toets vast (mag ook vóór PLAY). Hoogste toets is root. Terwijl de arp actief is op een track, loopt het patroon op die track stil door; bij loslaten hervat de sequencer. STOP en PLAY met dezelfde gehouden toets werkt in de hosttest. Akkoorden spelen na elkaar (mono); akkoord/inversie resetten bij herstart. Capture registreert gespeelde toetsen, niet alle gegenereerde arpeggionoten.

![Chord ARP (DEV 0.21)](soedoku/chord-021.png)

## 07 / Patterns & save
HOME lang: Pattern Library. K2 kiest USER of FACTORY; K1 slot, zwarte toetsen track, OCT −/+ bank. USER: SEL laadt; SAVE twee keer binnen 4 s schrijft huidige clip naar gekozen slot. EDIT gevolgd door SEL binnen 4 s wist acht slots in de gekozen rij van één track. Klankinstellingen blijven; gewiste slots worden niet vrij voor factory import. Stop playback en bewaar edits eerst. Bij stroomuitval kan een rij gedeeltelijk gewist zijn.

FACTORY: K3 kiest FREEPARTY, TRIBE ROLL, ACID SQUAT, GABBER, HARDTEK, RAGGA TEK, PSY TRIBE of BROKEN TEK. K1 kiest FREE-slot, SEL twee keer importeert zes actieve tracks en vier lege tracks. Tempo is suggestie, slot 1 gereserveerd. SAVE twee keer buiten library bewaart alles, SAVE gevolgd door tracktoets bewaart de clip, SAVE gevolgd door GLO bewaart instellingen. Autosave standaard aan, na 5 s rust gestopt, maximaal eens per 30 s, met guards. Geen vervanging voor back-up.

![Pattern Library DEV 0.9](soedoku/pattern-library.png)

## 08 / Global & diagnose
K3/OCT −/+ kiest Session, Audio, Controls, Display, System, About. K1 rij, K2 waarde. Master FX bevat de DJ-filter, dirt, sends en compressor; deze staan niet langer dubbel in Global. Display: software Screen Dim 100/75/50/25%. System: CPU, Audio XRUNS, batterij. GLO vasthouden + SELECT verandert tempo zonder menu. Bij ritmeproblemen: noteer rates, swing, tracklengtes, engines, FX, CPU en XRUNS voor/na. Een stijgende XRUN-teller wijst op gemiste audiobuffers. Test een simpele rechte 16-step-groove, daarna één voor één engines en FX aan.

## 09 / Hardwaretest
Zie [Hardwaretest](HARDWARE-TEST.md). Test destructieve acties alleen in wegwerpclips. Deel geen privé-flashdump of apparaat-ID. De firmware is gebaseerd op TRIBE, X0X en Felucca, met ORBIT-adaptaties en GABBERKIX-shaper. Zie [LICENSING.md](../LICENSING.md). Onafhankelijk GPL-3.0-only project, geen officiële M-VAVE-firmware.

## DEV 0.23 / Extra functies

Undo / redo: gestopt EDIT vasthouden en OCT −/+ tikken. Eén bewerkingsstap per huidige clip/engine, niet voor flashwissen, enginewissels of eerdere sessies. SEQ vasthouden en EDIT tikken genereert een nieuw willekeurig patroon, met undo. Complete benoemde projecten: lokaal via tools/soedoku_projects.py met een gecontroleerde M-Flasher .bin/.json-back-up; geen interne projectslots. Het script schrijft nooit naar hardware. CPU: minder overbodige DSP- en UI-berekeningen, bij ≥80% gemeten audio-CPU wordt tijdens playback de schermverversing afgeremd. Hostbenchmark geeft identieke audio en beperkte snelheidswinst; fysieke CPU-drops nog te testen.

## DEV 0.24 / CPU-diagnose

Bediening gelijk aan 0.23. De bestaande mono-master wordt eenmaal berekend; beide uitgangen krijgen hetzelfde signaal. Bij hoge belasting tekent het scherm minder vaak. AUDIO XRUNS telt ook gemeten overschrijdingen van de circa 11,6 ms audiodeadline. Vergelijk niet absolute tellerstanden tussen versies; noteer het verschil binnen één test. Test een identieke groove op vaste BPM met FX uit, daarna FX één voor één aan. Noteer CPU, PEAK, XRUNS voor/na en of USB aangesloten was. Geen fysieke prestatiewinst bewezen.

## DEV 0.25 / Performance profiler

GLO → SYSTEM: DSP V/M/O toont drie percentages van de audiodeadline (circa 11,6 ms): sequencer + voices, mixer + effecten en master/output. De waarden horen bij het drukste gemeten halve bufferblok in een venster van 32 blokken. IRQ GAPS telt intervallen tussen audio-interrupts langer dan 1,5 maal de nominale periode. Ook flashoperaties kunnen deze teller laten stijgen; nul sluit andere oorzaken niet uit. Vergelijk tellerstanden voor/na 60 s playback zonder opslaan. Stuur een foto van SYSTEM tijdens de drops. De profiler voegt nog niet fysiek gemeten overhead toe. De Markdown-handleiding is de onderhouden bron voor deze handleiding. De DEV 0.25-broncode is geïmporteerd en alle 38 host-regressietests zijn geslaagd.
