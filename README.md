# SHAMPLE for Octatrack

**For the Elektron Octatrack MKII, OS 1.40C only.**

SHAMPLE ("sham sample") records what comes out of the main outputs, from bar to bar, straight to the card: hold
FUNC and press REC3 to start on the next bar, again to stop on a bar. A module for [octabam](https://github.com/sambanks/octabam), riding its STEM
REC recorder. You build it into an image from your own copy of OS 1.40C.

By Robbie (designed and tested on an Octatrack MKII). GPL-3.0.

> **Status: build 38** (10 Dec 2026), the build running on Robbie's Octatrack.

> **Also for the Octatrack, each in its own repo:** [OCTASEQ](https://github.com/ClaidArremer/octatrack-octaseq) (sequencer types, an arp and a scale keyboard), [DIGISLICE](https://github.com/ClaidArremer/octatrack-digislice) (a slice machine for sample chains), [MOCKTRON](https://github.com/ClaidArremer/octatrack-mocktron) (a master stage on the main outs) and [MASHUP](https://github.com/ClaidArremer/octatrack-mashup) (beat-repeat and stutter on the main outs). Each builds on its own, or together in one image.

> Unofficial and unsupported, not made or endorsed by Elektron. Flashing a non-official OS is at your own
> risk: see octabam's [BUILDING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/BUILDING.md) for recovery. Built images contain
> Elektron's OS: never share them. Share this source instead.

## SHAMPLE (FUNC + REC3)

**Hold FUNC and press REC3** to record what comes out of the main outputs, from bar to bar, straight to the card.

| When | FUNC + REC3 does |
|---|---|
| the sequencer is playing | arms: recording starts on the next bar's downbeat (the screen says SHAMPLE AT NEXT BAR, then SHAMPLE RECORDING) |
| the sequencer is stopped | arms: recording starts when you press PLAY (SHAMPLE AT PLAY) |
| armed, waiting | cancels (SHAMPLE CANCELLED) |
| recording | stops at the next bar's downbeat (SHAMPLE STOPS AT BAR, then SHAMPLE SAVED) |

- **The file:** `AUDIO/SHAMPLE/SHAMPLE YYMMDD-HHMM.wav` in the set (date and time from the Octatrack's clock; a second take in the same minute gets -2, -3 ...). 24-bit, 44.1 kHz, stereo, exactly the bars you recorded, to the sample, at any tempo, so it loops (build 33: a bar is rarely a whole number of the Octatrack's 16-sample audio blocks, so the take runs three blocks past the last bar and the file is cut to the bars' exact length: 4 bars at 120 = 352,800 samples, at 123 = 344,195). An `.ot` file beside it tells the Octatrack its tempo and length, so it plays in time on a Flex or Static machine.
- **The bar is the bar you hear.** The Octatrack's sequencer works about 20 ms ahead of its sound; SHAMPLE waits for the sound, so the file starts a fraction of a millisecond before the downbeat, not 20 ms early (measured in the emulator: 24 samples ahead mid-song, 32 from PLAY).
- **Stopping the sequencer stops the take** too (it is saved, ending where you stopped). A take can run up to 60 minutes.
- **Tails are cut** at the stop bar: a reverb or delay ringing past it is not in the file.
- What is recorded is the main mix as you hear it: every track, the master effects, the inputs' direct sound. Not the cue output.
- It is built on octabam's **STEM REC** (Yves Rosius), which joins this build: **UP + REC** opens STEM REC's own page, for recording any tracks as separate files. SHAMPLE borrows it for the take (MAIN only, 24-bit, its own folder) and gives STEM REC its own settings back. While a STEM REC take runs, FUNC + REC3 says STEM REC IS BUSY.
- **What it replaces:** stock's FUNC + REC3 opens the recordings menu (EDIT THIS RECORDING, SAVE THIS RECORDING, SAVE ALL RECORDINGS, GO TO MEMORY CONFIG). That shortcut is gone in this build; REC3 alone is untouched, and the recorders' buffers can still be saved from the audio editor (FILE).

## Build and install

You need an [octabam](https://github.com/sambanks/octabam) checkout set up as in its [BUILDING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/BUILDING.md),
with your own copy of OS 1.40C (made and tested with octabam at `ad1523f2`, 5 Dec 2026). It uses octabam's STEM REC and MEMORY modules. With [MASHUP](https://github.com/ClaidArremer/octatrack-mashup) in the same checkout, the two share one small STEM REC patch (`stems-hooks.patch`), whichever is installed first.

```bash
scripts/install-into-octabam.sh /path/to/octabam     # copies the module, its patches and the remix in
cd /path/to/octabam
make image REMIX=shample-alone BUILD=1 VERSION=SHAMPLE1
```

This writes:
- `out/OCTATRACK_SHAMPLE1.bin`: copy it to the CF card root, then PROJECT > SYSTEM > OS UPGRADE.
- `out/OCTATRACK_OS1.40C_SHAMPLE1.syx`: the same image, for flashing over MIDI.

Raise BUILD each time you flash. `remixes/shample-alone` is the stock Octatrack with SHAMPLE added. To put it in a
remix of your own (with the others above, say), add `"SHAMPLE"` and what it needs to the remix's `modules`
(see octabam's [COMPOSING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/COMPOSING.md) and `remixes/shample-alone/remix.py`).

To go back to stock, flash Elektron's OS 1.40C.

> Unofficial and unsupported, not made or endorsed by Elektron. Flashing a non-official OS is at your own
> risk: see octabam's [BUILDING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/BUILDING.md) for recovery. Built images contain
> Elektron's OS: never share them. Share this source instead.

## Credits

- SHAMPLE rides octabam's STEM REC by [yvesrosius](https://github.com/yvesrosius) (`octabam/patches/stems-shample.patch` adds SHAMPLE's folder, file name and wait for the bar to it).
- Firmware addresses are from octabam's reverse-engineering notes (`docs/firmware/`).

## Licence

GPL-3.0. See [LICENSE](LICENSE).
