# LOTUS 39

A Buddha-machine inspired sound machine for the M-VAVE FM-1.

**[v0.8.0 release](https://github.com/kosshii01/lotus39/releases/tag/v0.8.0) — hardware operation confirmed by the project owner.**

![LOTUS 39 LCD illustration](docs/lcd.svg)

[Website](https://kosshii01.github.io/lotus39/) · [Browser panel](https://kosshii01.github.io/lotus39/emu/) · [Cheat sheet](docs/cheatsheet/index.html) · [Local build guide](docs/BUILD.md) · [Build checks](https://github.com/kosshii01/lotus39/actions)

## Features

- 39 full-length tracks in the personal audio bank, with single-track or all-track looping.
- Ultra-compact sparse MDCT audio codec.
- DRIVE, TONE, NOISE and ROOM controls, including the v0.3.2 tone revision.
- Local RFM1/WASM browser panel, printable bilingual cheat sheet and experimental local-file Foma Web MIDI installer.

## Try in the browser

Open the browser panel and select a trusted local LOTUS39_v032.rfm1 file. Switch on using the power button. The file stays on your device. The panel is a WASM application simulator; the standard Foma emulator can be built locally using the guide above. RFM1 files must never be flashed to hardware.

## Audio and builds

The original recovered recordings remain the reference bank for personal builds. Their redistribution rights have not been verified; this public repository does not include the recordings or binaries embedding them. Use your own lawfully obtained audio and the local build tools. Attribution is not a redistribution license. No synthetic replacement music is used as the official audio bank. CI generates non-musical test signals solely to verify builds.

The project is independent of M-VAVE and is not submitted to The Firmware Hub.

See [CREDITS.md](CREDITS.md) and [AUDIO_LICENSE.md](AUDIO_LICENSE.md). No automatic device flashing. The [local-file installer](https://kosshii01.github.io/lotus39/install/) accepts trusted FM-1 FWSC files and hash-verified official V15. The hardware-confirmed v0.8.0 reference FWSC is personal-only because audio redistribution rights are unverified; the public release provides source and a local reconstruction kit. No files are uploaded. 

## v0.5.0

Hardware LCD initialization uses the FM-1 SDK's positive and negative gamma tables (voltage and inversion unchanged). Saturated palette is default; GLO toggles a brighter palette. Four effect encoders use independent speed-sensitive increments of 1, 2, 4 or 8, with precise first detents and reversals. Physical display and controls require user validation. The v0.3.2 local RFM1 remains usable; it does not contain these changes.

## v0.5.0 hardware controls

Default saturated palette; GLO switches to brighter colors (not a backlight voltage change). SEL restores 25/30/12/15, FX clears, ENV sets toy mode. Track selection is restored at boot, including automatically advanced tracks after a 350 ms settle. SAVE forces a checkpoint. The target uses two reserved settings sectors as an append-only CRC-protected journal; a power cut before the checkpoint may restore the previous track. Four FX encoder inputs accept single Gray-code transitions after initialization; other encoders are unchanged. Physical speed, color and storage behavior still need validation. Version 0.5.0 gives the upstream updater a new identity FM-1_945 (minor digit). The old RFM1 is unchanged.

## v0.6.0 display and persistence

The normal physical LCD palette is adjusted using side-by-side photographs of v0.5.0 hardware and the v0.3.2 web emulator. The red background is RGB(232,0,0), the green number panel RGB(212,209,90); darker details and gold highlights are adjusted as well. Exact colorimetric matching is not established: the LCD and monitor have different native gamut, and camera exposure and white balance affect measurements. The bright GLO palette and SDK gamma values are unchanged. GLO is now stored with the current track in the CRC-protected journal; old track-only records remain readable. GLO toggles request an immediate checkpoint, or after selection settles if audio has not acknowledged the current track. No audio or DSP changes. Target identity FM-1_946. The original RFM1 remains the visual reference, not an updated v0.6.0 emulator.

## v0.7.0 persistent effect controls

DRIVE, TONE, NOISE and ROOM now persist with track and GLO in the same 16-byte CRC-protected journal record. Automatic save after 350 ms of stable values; FX/SEL/ENV/GLO and SAVE request immediate checkpoints. Existing v0.5.0/v0.6.0 records restore track/GLO and use the default FX values until a new record is written. Identical settings are never re-written. Power loss before a checkpoint may restore the previous settings. The palette, DSP, audio bank and encoder acceleration are unchanged. Target identity FM-1_947. The older RFM1 browser build is unchanged.

## v0.8.0 transport fixes

Boot still auto-plays the saved track. SELECT/PRESETS/ALGORITHM, OCT±, keys and REC preserve play/pause state. PLAY toggles pause/resume; HOME stops and rewinds. Stopped audio is silent even with NOISE and ROOM at maximum. Audio processing waits for initialization and owns DSP resets. Deferred SAVE/preset/GLO checkpoints survive a pending track change. The tone filter uses widened intermediate products to prevent possible signed overflow without altering its intended fixed-point formula. Regression tests cover the selector/transport matrix, pause position, boot, save and silence. Hardware validation is still required. The original audio bank, palette, codec and encoder tuning are unchanged. Target identity FM-1_948.
