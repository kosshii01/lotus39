"""Build a non-audio placeholder with the reference bank's layout, not its samples."""
import numpy as np
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from pack import arr,C,W,G
S=[1096320,185472,155184,199344,72960,576096,522432,127344,414192,65376,111744,29808,70128,139440,151488,164640,127728,393264,201264,389040,165312,172128,107184,130608,189600,25344,95136,149232,183024,125568,42528,42528,20016,123744,87456,95856,6960,23280,151728]
n=416724
# Every frame has zero gain codes: silent. A distinctive varying marker in gain bytes
# keeps the compiler from reducing the table to constant zero. No original audio.
bank=bytearray(n)
for i in range(0,n,14):bank[i]=(i//14*73+37)%256
tracks=[];off=0
for s in S:
 hops=(s+239)//240;tracks.append((off,s,hops));off+=(hops+1)*14
assert off==n
h='#pragma once\n#include <stdint.h>\n#define BANK_RATE 6000u\n#define BANK_N 240u\n#define BANK_COUNT 39u\n#define BANK_PEAKS 8u\n#define BANK_STRIDE 14u\ntypedef struct {uint32_t offset,samples,hops;} Track;\n'
h+=arr('cos_table','int16_t',C)+arr('window_table','int16_t',W)+arr('gain_table','int32_t',G)+arr('bank','uint8_t',bank)
h+='static const Track tracks[BANK_COUNT]={\n'+''.join('{%d,%d,%d},\n'%t for t in tracks)+'};\n'
p=Path(sys.argv[1]);p.mkdir(parents=True,exist_ok=True);(p/'bank.h').write_text(h);(p/'placeholder.bin').write_bytes(bank)
