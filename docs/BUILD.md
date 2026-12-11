# Local build and validation

The public repository contains code, not the reference recordings.

1. Install Python, Git and Docker Desktop; start Docker.
2. Use an authorized local ZIP of 39 PCM WAV files named n01.wav through n39.wav (16 kHz, signed 16-bit mono).
3. From the repository root:

```powershell
python -m pip install -r requirements.txt
python pack.py C:\path\wav.zip ..\lotus-private-bank --peaks 8 --previews
python tools/build_local.py --bank ..\lotus-private-bank\bank.h --out ..\lotus-private-web
python -m http.server 8000 --directory ..\lotus-private-web
```

Open http://localhost:8000/emu/#emulator. The builder uses the standard upstream Foma panel. On a capacity error, regenerate with --peaks 6. The previous reference bank measured 416724 bytes (8 peaks), or 327426 bytes (6 peaks). These sizes exclude all executable and tables.

The pinned Foma API has been inspected, but this precise target build is not yet hardware verified. The local build can request an experimental target with --target. The resulting FWSC is deliberately withheld from the web installer and named UNVERIFIED_DO_NOT_FLASH.fwsc. Do not install until capacity, firmware identity uniqueness (FM-1_94 is provisional), timing, hardware and recovery are tested. This project does not flash devices automatically.

For the independent browser panel on GitHub Pages, select the previously generated LOTUS39_v032.rfm1 file. This is a WASM application simulator, not a JieLi CPU emulator. Never flash RFM1 to hardware.

## Release gates
- Native build and memory map pass; CPU/audio deadlines verified.
- Unique update identity and compatibility with flash variants.
- Real-device tests, update switching, stock restoration and rescue.
- Confirm all distributed sound rights; build using the release bank.
- Publish exact source and notices plus tested FWSC, checksum and matching Foma Web MIDI site.
