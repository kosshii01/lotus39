## LOTUS 39 v0.8.0 — Transport and stability update

Custom firmware for the M-VAVE FM-1. Target identity: **FM-1_948**.

### Changes
- Power-on automatically plays the saved track.
- SELECT, PRESETS, ALGORITHM, OCT +/- and keyboard selection preserve playback or stop state.
- PLAY pauses/resumes; HOME stops and rewinds; REC rewinds without starting playback.
- Silent stop even with NOISE and ROOM enabled.
- Audio initialization and deferred SAVE fixes; widened TONE arithmetic.
- Persistent track, GLO and all four effects; existing palette and encoder acceleration retained.

### Verification
- **Physical device operation confirmed by the project owner**, 2026-12-12 JST. This is owner-reported hardware validation, not an independent test of every device or flash variant.
- [Regression tests, UBSan, 600-record flash journal simulation and WASM build](https://github.com/kosshii01/lotus39/actions/runs/48830513909): passed.
- [JieLi target build](https://github.com/kosshii01/lotus39/actions/runs/48830514029): passed.
- Source tag identifies the exact tested firmware commit: 28fd39844e76c9e7ad6da5f237e8b2809cab3a3d.
- Personal reference FWSC SHA-256: `0cde2eaeca3736ce51f8f4df9cf85e84e5aa8ccf6a7389a295a54cd95d4709e3`.

### Downloads and installation
The public release provides source and an offline reconstruction kit without the original recordings. Their redistribution permission is unverified. The kit requires the matching, lawfully obtained local compressed bank; it rejects any output that differs from the tested reference FWSC hash. The silent template inside is **NOT FOR FLASHING**. The original-audio FWSC is not hosted here.

- [Web installer](https://kosshii01.github.io/lotus39/install/)
- [Cheat sheet](https://kosshii01.github.io/lotus39/cheatsheet/)
- [Local build guide](https://github.com/kosshii01/lotus39/blob/v0.8.0/docs/BUILD.md)
- [Credits](https://github.com/kosshii01/lotus39/blob/v0.8.0/CREDITS.md) · [Audio rights](https://github.com/kosshii01/lotus39/blob/v0.8.0/AUDIO_LICENSE.md)

### 日本語
実機での動作確認を受け、通常リリースに昇格しました。停止中に選曲しても自動再生せず、電源ON時の自動再生・再生中の選曲は維持しています。元音源の再配布許諾が未確認のため、公開物はソースコードと音源なしのローカル再構築キットです。キット内の無音テンプレートを直接書き込まないでください。
