#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse,io,zipfile,csv,hashlib
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly
from scipy.io import wavfile
N=240; RATE=6000
G=np.rint(2**(np.arange(256)/16)).astype(np.int32)
C=np.rint(32767*np.cos(2*np.pi*np.arange(8*N)/(8*N))).astype(np.int16)
W=np.rint(32767*np.sin(np.pi*(np.arange(2*N)+.5)/(2*N))).astype(np.int16)
phase=(2*np.arange(2*N)[:,None]+1+N)*(2*np.arange(N)[None,:]+1)%(8*N)
M=C[phase].astype(np.float32)/32767; win=W.astype(np.float32)/32767

def encode(x,k):
 nh=(len(x)+N-1)//N
 padded=np.pad(x,(N,(nh+1)*N-len(x))).astype(np.float32)
 f=np.lib.stride_tricks.sliding_window_view(padded,2*N)[::N]
 a=(f*win)@M*(2/N)
 weight=np.minimum(1.6,1+np.arange(N)/180)
 sel=np.argpartition(np.abs(a)*weight,-k,axis=1)[:,-k:];sel.sort(axis=1)
 v=np.take_along_axis(a,sel,axis=1)
 gain=np.clip(np.ceil(np.log2(np.maximum(1,np.max(np.abs(v),axis=1)))*16),0,255).astype(int)
 q=np.clip(np.rint(15*np.sqrt(np.abs(v)/G[gain,None])),0,15).astype(int)
 codes=sel|(q<<8)|((v<0).astype(int)<<12)
 out=bytearray();stride=1+(13*k+7)//8
 for g,row in zip(gain,codes):
  p=sum(int(c)<<(13*j) for j,c in enumerate(row));out.append(int(g));out.extend(p.to_bytes(stride-1,'little'))
 return bytes(out),nh

def decode(b,k,n):
 stride=1+(13*k+7)//8;prev=np.zeros(N,np.int32);out=[]
 for i in range(0,len(b),stride):
  g=G[b[i]];p=int.from_bytes(b[i+1:i+stride],'little');acc=np.zeros(2*N,np.int32)
  for j in range(k):
   c=(p>>(13*j))&8191;ix=c&255;q=(c>>8)&15;v=int(g*q*q//225);v=-v if c&4096 else v
   acc+=(v*C[phase[:,ix]].astype(np.int32))>>15
  y=((acc.astype(np.int64)*W.astype(np.int64))>>15).astype(np.int32)
  if i:out.append(np.clip(prev+y[:N],-32768,32767).astype(np.int16))
  prev=y[N:]
 return np.concatenate(out)[:n]

def arr(name,typ,a):
 return f'static const {typ} {name}[{len(a)}]={{\n'+''.join(','.join(str(int(x)) for x in a[i:i+24])+',\n' for i in range(0,len(a),24))+'};\n'

def main():
 p=argparse.ArgumentParser();p.add_argument('zip');p.add_argument('out',type=Path);p.add_argument('--peaks',type=int,choices=[6,7,8],default=8);p.add_argument('--previews',action='store_true');a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True);k=a.peaks
 bank=bytearray();tracks=[];report=[];total=0
 with zipfile.ZipFile(a.zip) as z:
  assert z.testzip() is None
  for i in range(1,40):
   name=f'n{i:02}.wav';matches=[n for n in z.namelist() if Path(n).name.lower()==name];assert len(matches)==1,name
   raw=z.read(matches[0]);sr,x=wavfile.read(io.BytesIO(raw));assert sr==16000 and x.ndim==1 and x.dtype==np.int16 and len(x)>0
   y=np.clip(np.rint(resample_poly(x.astype(float),3,8)),-32768,32767).astype(np.int16)
   b,nh=encode(y,k);d=decode(b,k,len(y));assert len(d)==len(y)
   tracks.append((len(bank),len(y),nh));bank.extend(b);total+=len(x)/sr
   yf=y.astype(float);df=d.astype(float);snr=10*np.log10((np.sum(yf*yf)+1)/(np.sum((yf-df)**2)+1))
   report.append([name,len(x),len(y),len(x)/sr,len(b),round(snr,2),hashlib.sha256(raw).hexdigest()]);print(name,len(b),round(snr,2),flush=True)
   if a.previews:
    (a.out/'decoded').mkdir(exist_ok=True);wavfile.write(a.out/'decoded'/name,RATE,d)
 assert len(bank)<450*1024
 (a.out/'bank.bin').write_bytes(bank)
 h='#pragma once\n#include <stdint.h>\n#define BANK_RATE 6000u\n#define BANK_N 240u\n#define BANK_COUNT 39u\n#define BANK_PEAKS '+str(k)+'u\n#define BANK_STRIDE '+str(1+(13*k+7)//8)+'u\ntypedef struct {uint32_t offset,samples,hops;} Track;\n'
 h+=arr('cos_table','int16_t',C)+arr('window_table','int16_t',W)+arr('gain_table','int32_t',G)+arr('bank','uint8_t',bank)
 h+='static const Track tracks[BANK_COUNT]={\n'+''.join('{%d,%d,%d},\n'%t for t in tracks)+'};\n';(a.out/'bank.h').write_text(h)
 with (a.out/'manifest.csv').open('w',newline='') as f:
  w=csv.writer(f);w.writerow(['track','original_samples','reconstructed_samples','seconds','encoded_bytes','bandlimited_SNR_dB','source_sha256']);w.writerows(report)
 print('TOTAL',len(bank),total,'seconds; table bytes',C.nbytes+W.nbytes+G.nbytes+39*12)
if __name__=='__main__': main()
