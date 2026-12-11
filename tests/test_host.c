#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "../src/main.c"
static int btn=-1,k=-1,enc[7];static uint32_t clockms;static int32_t out[512];static uint32_t nv[3]={LOTUS_TRACK_MAGIC,7,LOTUS_DEFAULT_FX};static unsigned saves;
int settings_load(void*p,uint32_t n){memcpy(p,nv,n);return 0;}int settings_save(const void*p,uint32_t n){memcpy(nv,p,n);saves++;return 0;}
uint32_t millis(void){return clockms+=10;}int32_t encoder(int e){int x=enc[e];enc[e]=0;return x;}int button_pressed(int b){if(btn==b){btn=-1;return 1;}return 0;}int key_pressed(int i){if(i==k){k=-1;return 1;}return 0;}
void clear(uint16_t c){(void)c;}int text(int x,int y,const char*s,uint16_t c,int f){(void)y;(void)c;return x+(int)strlen(s)*(f?16:8);}void pixel(int a,int b,uint16_t c){(void)a;(void)b;(void)c;}void line(int a,int b,int c,int d,uint16_t e){(void)a;(void)b;(void)c;(void)d;(void)e;}
void rect(int a,int b,int c,int d,uint16_t e){(void)a;(void)b;(void)c;(void)d;(void)e;}void frame(int a,int b,int c,int d,uint16_t e){rect(a,b,c,d,e);}void led_button(int a,int b){(void)a;(void)b;}void led_key(int a,int b){(void)a;(void)b;}
static void block(void){memset(out,0,sizeof(out));audio(out,256);for(int i=0;i<512;i+=2){assert(out[i]==out[i+1]);assert(out[i]>=-32768&&out[i]<=32767);}}
static void press(int b){btn=b;loop();block();}
int main(void){
 Decoder d;for(uint32_t t=0;t<BANK_COUNT;t++){decoder_start(&d,t);int any=0;for(uint32_t i=0;i<tracks[t].samples;i++)any|=(decoder_sample(&d)!=0);assert(any);assert(d.frame==tracks[t].hops);}
 EncoderAccel e={0};assert(accelerated(&e,1,1000)==1);assert(accelerated(&e,1,1100)==1);assert(accelerated(&e,1,1140)==2);assert(accelerated(&e,1,1160)==4);assert(accelerated(&e,1,1170)==8);assert(accelerated(&e,-1,1175)==-1);assert(accelerated(&e,-4,1215)==-32);assert(accelerated(&e,-1,1600)==-1);EncoderAccel other={0};assert(accelerated(&other,1,1601)==1);assert(accelerated(&e,0,1700)==0);
 setup();block();uint16_t base_red=red;press(BTN_GLO);assert(vivid&&red!=base_red&&nv[1]==(7u|LOTUS_GLO_BIT));press(BTN_GLO);assert(!vivid&&red==base_red&&nv[1]==7u);assert(playing&&track==7);select_track(0);block();assert(track==0);press(BTN_OCT_DOWN);assert(track==38);press(BTN_OCT_UP);assert(track==0);enc[ENC_SELECT]=5;loop();block();assert(track==5);k=24;loop();block();assert(track==24);
 press(BTN_FX);assert(params==0&&nv[2]==0);press(BTN_PLAY);assert(!playing);block();for(int i=0;i<512;i++)assert(!out[i]);press(BTN_PLAY);assert(playing);
 press(BTN_ENV);assert(params==(65u|(65u<<8)|(36u<<16)|(20u<<24)));press(BTN_SEL);assert(params==LOTUS_DEFAULT_FX&&nv[2]==LOTUS_DEFAULT_FX);
 for(int i=0;i<4;i++)enc[ENC_KNOB1+i]=100;loop();block();assert(params==0x64646464u&&nv[2]==LOTUS_DEFAULT_FX);unsigned nsave=saves;clockms+=350;loop();block();assert(nv[2]==0x64646464u&&saves==nsave+1);clockms+=1000;loop();block();assert(saves==nsave+1);
 press(BTN_FX);assert(params==0);select_track(36);block();assert(track==36);
 for(int i=0;i<100;i++)block();assert(track==36);press(BTN_SEQ);
 for(int i=0;i<10000&&track==36;i++)block();assert(track==37);
 press(BTN_HOME);assert(!playing);press(BTN_SAVE);assert(nv[1]==37&&saves>0);
 nv[1]=19u|LOTUS_GLO_BIT;nv[2]=0x64002a11u;setup();block();assert(vivid&&track==19&&red==RGB(255,0,0)&&params==0x64002a11u);loop();block();assert(params==0x64002a11u);assert(ui_fx[0]==17&&ui_fx[1]==42&&ui_fx[2]==0&&ui_fx[3]==100);
 puts("PASS: all 39 decoders, selection, pause, looping, FX values, mono, GLO and four FX persistence, debounce and boot restore");return 0;
}
