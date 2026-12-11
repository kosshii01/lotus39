#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Patch pinned Foma, using its existing flash driver and settings range."""
from pathlib import Path
import sys
root=Path(sys.argv[1])
p=root/'platform/hal/fm1_input.h';s=p.read_text()
a='''            fm1_in.enc_still[e] = 0;
            continue;
        }
        if (fm1_in.enc_prev[e] == 0xFF)'''
b='''            fm1_in.enc_still[e] = 0;
            /* FX encoders: accept each sampled Gray-code transition once
             * initialized. Net transitions still cancel contact bounce. */
            if (e < 2u || e > 5u || fm1_in.enc_prev[e] == 0xFF)
                continue;
        }
        if (fm1_in.enc_prev[e] == 0xFF)'''
assert s.count(a)==1,'upstream decoder changed'
p.write_text(s.replace(a,b))
p=root/'platform/fm1.c';s=p.read_text()
a='int settings_load(void *p, uint32_t n) {'
assert s.count(a)==1
j=(Path(__file__).resolve().parent/'lotus_track_journal.h').read_text()
s=s.replace(a,j+'\n'+a+'\n  if(n==12u)return lt_load(p);')
a='int settings_save(const void *p, uint32_t n) { /* p is in RAM (the flash driver wants it) */'
assert s.count(a)==1
s=s.replace(a,a+'\n  if(n==12u)return lt_save(p);')
p.write_text(s)
print('Applied per-FX fast quadrature and two-sector state journal')
