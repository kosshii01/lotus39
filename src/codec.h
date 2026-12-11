/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include "bank.h"
static int32_t clamp(int32_t x,int32_t lo,int32_t hi){return x<lo?lo:x>hi?hi:x;}
/* 40 ms hop, 80 ms sine window. Independent frames, no heap or floating point. */
typedef struct {int32_t tail[BANK_N];int16_t hop[BANK_N];uint32_t track,frame,cursor;} Decoder;
static void decode_frame(Decoder *d,uint32_t fi){
 const uint8_t *p=bank+tracks[d->track].offset+fi*BANK_STRIDE;
 int32_t v[BANK_PEAKS];static int32_t acc[2*BANK_N];uint32_t k[BANK_PEAKS],bits=0,nb=0,byte=1;
 for(uint32_t j=0;j<BANK_PEAKS;j++){
  while(nb<13){bits|=(uint32_t)p[byte++]<<nb;nb+=8;}
  uint32_t c=bits&8191u;bits>>=13;nb-=13;k[j]=c&255u;
  uint32_t q=(c>>8)&15u;v[j]=gain_table[p[0]]*(int32_t)(q*q)/225;if(c&4096u)v[j]=-v[j];
 }
 for(uint32_t i=0;i<2*BANK_N;i++)acc[i]=0;
 for(uint32_t j=0;j<BANK_PEAKS;j++){
  uint32_t step=2*(2*k[j]+1),ph=(1+BANK_N)*(2*k[j]+1)%(8*BANK_N);
  for(uint32_t i=0;i<2*BANK_N;i++){acc[i]+=(v[j]*cos_table[ph])>>15;ph+=step;if(ph>=8*BANK_N)ph-=8*BANK_N;}
 }
 for(uint32_t i=0;i<BANK_N;i++){
  int32_t a=(int32_t)(((int64_t)acc[i]*window_table[i])>>15);
  int32_t b=(int32_t)(((int64_t)acc[i+BANK_N]*window_table[i+BANK_N])>>15);
  d->hop[i]=(int16_t)clamp(d->tail[i]+a,-32768,32767);d->tail[i]=b;
 }
}
static void decoder_start(Decoder *d,uint32_t t){d->track=t;d->frame=1;d->cursor=0;for(uint32_t i=0;i<BANK_N;i++)d->tail[i]=0;decode_frame(d,0);decode_frame(d,1);}
static int32_t decoder_sample(Decoder *d){uint32_t i=d->cursor++;if(i&&i%BANK_N==0)decode_frame(d,++d->frame);return d->hop[i%BANK_N];}
