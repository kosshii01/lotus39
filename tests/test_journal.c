#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define SETTINGS_AT 0u
#define SETTINGS_END 12288u
static uint8_t flash[SETTINGS_END];static int flash_ok=1,erases,fail_write;
static uint32_t crc32(uint32_t c,const uint8_t*p,uint32_t n){while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320u:0);}return c;}
static int st_read(uint32_t off,void*p,uint32_t n){assert(off>=4096&&off+n<=sizeof flash);memcpy(p,flash+off,n);return 0;}
static int fl_erase4k(uint32_t off,uint32_t*t){assert(off==4096||off==8192);memset(flash+off,255,4096);*t=1;erases++;return 0;}
static int fl_write(uint32_t off,const uint8_t*p,uint32_t n){assert(off>=4096&&off+n<=sizeof flash);unsigned k=fail_write?7:n;for(unsigned i=0;i<k;i++){assert((flash[off+i]&p[i])==p[i]);flash[off+i]&=p[i];}return fail_write?-1:0;}
#include "../tools/lotus_track_journal.h"
int main(void){memset(flash,255,sizeof flash);uint32_t p[2]={LT_MAGIC,0},q[2];assert(lt_load(q));for(int i=0;i<600;i++){p[1]=i%39;assert(!lt_save(p));lt_ready=0;assert(!lt_load(q)&&q[0]==LT_MAGIC&&q[1]==p[1]);}assert(erases==2);unsigned old=p[1];p[1]=(old+1)%39;fail_write=1;assert(lt_save(p));lt_ready=0;assert(!lt_load(q)&&q[1]==old);fail_write=0;assert(!lt_save(p));lt_ready=0;assert(!lt_load(q)&&q[1]==p[1]);p[1]=17u|0x100u;assert(!lt_save(p));lt_ready=0;assert(!lt_load(q)&&q[1]==p[1]);p[1]=0x200u;assert(lt_save(p));p[1]=39u|0x100u;assert(lt_save(p));p[1]=17u;assert(!lt_save(p));lt_ready=0;assert(!lt_load(q)&&q[1]==17u);for(unsigned i=0;i<4096;i++)assert(flash[i]==255);puts("PASS: 600 persistent records, sector rollover, interrupted write, recovery, reserved range");}
