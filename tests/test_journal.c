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
static void reload(uint32_t *q,uint32_t t,uint32_t p){lt_ready=0;assert(!lt_load(q)&&q[0]==LT_MAGIC&&q[1]==t&&q[2]==p);}
int main(void){
 memset(flash,255,sizeof flash);uint32_t p[3]={LT_MAGIC,0,LT_DEFAULT_FX},q[3];
 assert(lt_load(q));
 uint32_t legacy[4]={LT_MAGIC,17,17u|256u,0};legacy[3]=lt_check(legacy);
 memcpy(flash+4096,legacy,sizeof legacy);reload(q,17u|256u,LT_DEFAULT_FX);
 for(int i=0;i<600;i++){
  p[1]=(i%39)|((i%2)?256u:0u);p[2]=(i%101)|((uint32_t)((i+1)%101)<<8)|((uint32_t)((i+2)%101)<<16)|((uint32_t)((i+3)%101)<<24);
  assert(!lt_save(p));reload(q,p[1],p[2]);
 }
 assert(erases==2);uint32_t old=p[1],old_fx=p[2];p[1]=(old&256u)|(((old&63u)+1)%39);p[2]=0x64640000;
 fail_write=1;assert(lt_save(p));reload(q,old,old_fx);fail_write=0;assert(!lt_save(p));reload(q,p[1],p[2]);
 uint32_t seq=lt_seq;assert(!lt_save(p)&&lt_seq==seq);
 p[2]=0x65000000;assert(lt_save(p));p[2]=0;p[1]=39u;assert(lt_save(p));p[1]=0x200u;assert(lt_save(p));
 p[1]=38u|256u;p[2]=0x64646464u;assert(!lt_save(p));reload(q,p[1],p[2]);
 for(unsigned i=0;i<4096;i++)assert(flash[i]==255);
 puts("PASS: legacy migration, 600 mixed FX/GLO records, rollover, interrupted write, CRC recovery, bounds, deduplication and reserved range");
}
