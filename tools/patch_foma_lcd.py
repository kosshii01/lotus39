#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Apply only the FM-1 SDK gamma tables to the pinned Foma LCD sequence.
Do not change panel voltage, inversion, pixel format, scan direction or timing.
Source: Foma platform/mvave/board/lcd.inc, M-VAVE, GPL-3.0-only WITH GPL-3.0-linking-exception.
"""
from pathlib import Path
import sys
p=Path(sys.argv[1])/'platform/src/lcd.c'
s=p.read_text()
needle='    0x13, 0,                     /* NORON */'
if s.count(needle)!=1 or '0xE0, 14,' in s: raise SystemExit('Unexpected LCD sequence; review upstream')
gamma='    0xE0, 14, 0xd0,0x0d,0x14,0x0b,0x0b,0x07,0x3a,0x44,0x50,0x08,0x13,0x13,0x2d,0x32, /* positive gamma */\n    0xE1, 14, 0xd0,0x0d,0x14,0x0b,0x0b,0x07,0x3a,0x44,0x50,0x08,0x13,0x13,0x2d,0x32, /* negative gamma */\n'
s=s.replace(needle,gamma+needle)
s=s.replace('voltage and gamma stay at the defaults.','voltage stays at default; LOTUS 39 uses SDK gamma tables.')
p.write_text(s)
print('LCD: applied SDK E0/E1 gamma only')
