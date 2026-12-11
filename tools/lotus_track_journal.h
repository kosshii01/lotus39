/* SPDX-License-Identifier: GPL-3.0-only */
/* Two-sector append-only journal within Foma's reserved settings region.
 * Only one page program per record; keep the old sector until a newer record
 * is committed in the alternate sector. Do not touch OTA or application data. */
#define LT_MAGIC 0x4C333954u
#define LT_SLOTS 256u
/* Packed state: low six bits track, bit 8 GLO. Older track-only records remain valid. */
static int lt_state_valid(uint32_t v){return !(v&~0x13fu)&&(v&63u)<39u;}
#define LT_BASE (SETTINGS_AT+0x1000u)
_Static_assert(LT_BASE+0x2000u<=SETTINGS_END,"journal range");
static uint32_t lt_seq,lt_track,lt_sector,lt_next[2];
static int lt_valid,lt_ready;
static uint32_t lt_check(const uint32_t *r){return ~crc32(0xffffffffu,(const uint8_t*)r,12u);}
static int lt_init(void){
 if(lt_ready)return 0;
 if(!flash_ok)return -1;
 lt_valid=0;lt_seq=0;lt_sector=0;lt_next[0]=lt_next[1]=0;
 uint32_t block[64];
 for(uint32_t s=0;s<2;s++)for(uint32_t b=0;b<16;b++){
  if(st_read(LT_BASE+s*4096u+b*256u,block,sizeof block))return -1;
  for(uint32_t j=0;j<16;j++){
   uint32_t *r=block+j*4,idx=b*16+j;
   if(r[0]==0xffffffffu&&r[1]==0xffffffffu&&r[2]==0xffffffffu&&r[3]==0xffffffffu)continue;
   lt_next[s]=idx+1;
   if(r[0]!=LT_MAGIC||!lt_state_valid(r[2])||r[3]!=lt_check(r))continue;
   if(!lt_valid||(int32_t)(r[1]-lt_seq)>0){lt_valid=1;lt_seq=r[1];lt_track=r[2];lt_sector=s;}
  }
 }
 lt_ready=1;return 0;
}
static int lt_load(void *p){
 if(lt_init()||!lt_valid)return -1;
 uint32_t *r=p;r[0]=LT_MAGIC;r[1]=lt_track;return 0;
}
static int lt_save(const void *p){
 const uint32_t *v=p;if(v[0]!=LT_MAGIC||!lt_state_valid(v[1])||lt_init())return -1;
 if(lt_valid&&lt_track==v[1])return 0;
 uint32_t s=lt_sector,took;
 if(lt_next[s]>=LT_SLOTS){
  s^=1u;
  if(fl_erase4k(LT_BASE+s*4096u,&took)){lt_ready=0;return -1;}
  lt_next[s]=0;
 }
 uint32_t r[4]={LT_MAGIC,lt_seq+1u,v[1],0},verify[4];
 r[3]=lt_check(r);
 uint32_t off=LT_BASE+s*4096u+lt_next[s]*16u;
 if(fl_write(off,(const uint8_t*)r,sizeof r)||st_read(off,verify,sizeof verify)){lt_ready=0;return -1;}
 for(int i=0;i<4;i++)if(r[i]!=verify[i]){lt_ready=0;return -1;}
 lt_next[s]++;lt_valid=1;lt_sector=s;lt_seq=r[1];lt_track=v[1];return 0;
}
