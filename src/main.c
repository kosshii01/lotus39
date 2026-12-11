/* SPDX-License-Identifier: GPL-3.0-only */
#include "fm1.h"
#include "codec.h"
static volatile uint32_t ready,request,ack_request=~0u,params,playing_request=1,repeat_request=0,actual,progress,level;
static uint32_t ui_track,ui_seq,ui_play=1,ui_repeat,ui_fx[4]={25,30,12,15};
static uint32_t vivid; /* 0 = saturated default, 1 = brighter */
#define LOTUS_TRACK_MAGIC 0x4C333954u
#define LOTUS_DEFAULT_FX (25u|(30u<<8)|(12u<<16)|(15u<<24))
static uint32_t saved_state=0,observed_state=~0u,saved_fx=LOTUS_DEFAULT_FX,observed_fx=~0u,changed_at,save_attempt;
static int fx_valid(uint32_t p){for(unsigned i=0;i<4;i++)if(((p>>(8*i))&255u)>100u)return 0;return 1;}
#define LOTUS_GLO_BIT 0x100u
static int state_valid(uint32_t v){return !(v&~0x13fu)&&(v&63u)<BANK_COUNT;}
static int save_failed,save_pending;
typedef struct {uint32_t last;int32_t direction;} EncoderAccel;
static EncoderAccel fx_accel[4];
/* Per-knob speed, not a global timer. Reversal and the first detent are precise.
 * A batch of detents is normalized by its count to tolerate LCD drawing latency. */
static int32_t accelerated(EncoderAccel *s,int32_t d,uint32_t now){
 if(!d)return 0;
 d=clamp(d,-100,100);
 int32_t direction=d>0?1:-1;
 uint32_t count=(uint32_t)(d>0?d:-d),dt=now-s->last,step=1;
 if(s->direction==direction && dt<300u){
  uint32_t per=dt/count;
  step=per<18?8:per<36?4:per<75?2:1;
 }else if(count>1 && s->direction==direction){step=count>=8?8:count>=4?4:2;}
 s->last=now;s->direction=direction;
 return d*(int32_t)step;
}
static uint32_t seen,playing=1,phase,track,rng=0x12345678,position;
static Decoder dec;
static int32_t a,b,fade,noise_lp,env;
#define ROOM_N1 (SAMPLE_RATE*37u/1000u+1u)
#define ROOM_N2 (SAMPLE_RATE*59u/1000u+1u)
#define ROOM_AP (SAMPLE_RATE*7u/1000u+1u)
static int16_t room1[ROOM_N1],room2[ROOM_N2],room_ap[ROOM_AP];
static uint32_t r1,r2,rap,tone_clock;
static int32_t tone_low,tone_mid,tone_in,tone_out,tone_gain=256,room_lp1,room_lp2;
static void reset_fx(void){
 tone_low=tone_mid=tone_in=tone_out=0;tone_gain=256;tone_clock=0;
 noise_lp=env=room_lp1=room_lp2=0;r1=r2=rap=0;
 for(uint32_t i=0;i<ROOM_N1;i++)room1[i]=0;
 for(uint32_t i=0;i<ROOM_N2;i++)room2[i]=0;
 for(uint32_t i=0;i<ROOM_AP;i++)room_ap[i]=0;
}
static uint16_t red,dark,gold,cream,lcd,ink,shadow,light;
static uint32_t last_req=~0u,last_params=~0u,last_play=~0u,last_repeat=~0u,last_prog=~0u,last_level=~0u,last_draw;
static void digits(char *s,uint32_t n){s[0]='0'+(n/10)%10;s[1]='0'+n%10;s[2]=0;}
static void circle(int x,int y,int r,uint16_t c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)pixel(x+i,y+j,c);}
static void lotus(int x,int y){
 for(int i=0;i<16;i++){line(x,y-23,x-i/2,y-4+i/4,gold);line(x,y-23,x+i/2,y-4+i/4,gold);}
 for(int j=0;j<3;j++){line(x-1,y+4-j,x-23+j*2,y-15+j*3,gold);line(x+1,y+4-j,x+23-j*2,y-15+j*3,gold);line(x-23+j*2,y-15+j*3,x-8,y+5-j,gold);line(x+23-j*2,y-15+j*3,x+8,y+5-j,gold);}
 line(x-23,y+8,x+23,y+8,gold);line(x-19,y+10,x+19,y+10,cream);
}
static void corner(int x,int y){circle(x,y,4,shadow);circle(x,y,3,gold);line(x-2,y,x+2,y,dark);}
static void static_screen(void){
 clear(dark);rect(3,3,234,234,red);frame(4,4,232,232,gold);frame(8,8,224,224,shadow);line(9,9,230,9,light);line(9,9,9,230,light);
 corner(15,15);corner(225,15);corner(15,225);corner(225,225);
 text(29,13,"BUDDHA MACHINE",cream,FONT_SMALL);
#ifdef LOTUS_PRIVATE_BANK
 text(48,30,"39 CHANTS",gold,FONT_SMALL);
#else
 text(48,30,"TEST BANK",gold,FONT_SMALL);
#endif
 rect(15,51,107,77,shadow);frame(16,52,105,75,gold);rect(20,56,97,67,lcd);
 circle(176,83,44,shadow);circle(176,83,42,gold);circle(176,83,39,dark);circle(176,83,36,shadow);
 for(int y=-32;y<=32;y+=6)for(int x=-32;x<=32;x+=6)if(x*x+y*y<1140){circle(176+x,83+y,2,dark);pixel(175+x,82+y,light);}
 lotus(176,84);text(139,130,"LOTUS 39",gold,FONT_SMALL);
 rect(15,147,210,1,gold);text(16,150,"TONE CONTROLS",cream,FONT_SMALL);
 const char *names[4]={"DRIVE","TONE","NOISE","ROOM"};for(int i=0;i<4;i++){int x=16+i*53;text(x,172,names[i],gold,FONT_SMALL);frame(x,190,46,9,shadow);}
 text(29,217,"SELECT / PLAY",cream,FONT_SMALL);
}
static void draw(void){
 uint32_t t=actual,pr=progress,p=params,l=level;
 if(ack_request!=request){t=ui_track;pr=0;l=0;}
 if(last_req!=t||last_play!=ui_play||last_repeat!=ui_repeat){last_req=t;last_play=ui_play;last_repeat=ui_repeat;rect(21,57,95,65,lcd);char n[3];digits(n,t+1);text(25,60,n,ink,FONT_BIG);text(67,69,"/39",ink,FONT_SMALL);text(25,96,ui_play?(ui_repeat?"ALL":"LOOP"):"STOP",ink,FONT_SMALL);last_prog=~0u;led_button(BTN_PLAY,ui_play);led_button(BTN_SEQ,ui_repeat);for(int k=0;k<KEY_COUNT;k++)led_key(k,(uint32_t)k==t);}
 if(last_prog!=pr){last_prog=pr;rect(25,116,86,3,lcd);rect(25,116,(int)(pr*86/255),3,ink);}
 if(last_params!=p){last_params=p;for(int i=0;i<4;i++){uint32_t v=(p>>(i*8))&127;int x=16+i*53;rect(x+1,191,44,7,dark);rect(x+1,191,(int)(v*44/100),7,gold);rect(x,199,46,16,red);char n[4];if(v==100){n[0]='1';n[1]='0';n[2]='0';n[3]=0;}else digits(n,v);text(x+10,199,n,cream,FONT_SMALL);}}
 if(last_level!=l){last_level=l;rect(18,132,101,8,red);for(int i=0;i<12;i++)rect(19+i*8,133,6,5,(uint32_t)(i*21)<l?cream:shadow);}
}
static void select_track(int32_t t){while(t<0)t+=BANK_COUNT;ui_track=(uint32_t)t%BANK_COUNT;ui_seq=(ui_seq+1)&0xFFFFFFu;request=(ui_seq<<8)|ui_track;}
static void palette(void){
 if(vivid){red=RGB(255,0,0);dark=RGB(40,0,0);gold=RGB(255,192,0);cream=RGB(255,239,150);lcd=RGB(182,218,48);ink=RGB(16,32,0);shadow=RGB(110,0,0);light=RGB(255,72,16);}
 else{red=RGB(232,0,0);dark=RGB(48,0,0);gold=RGB(255,176,16);cream=RGB(255,224,125);lcd=RGB(212,209,90);ink=RGB(24,40,8);shadow=RGB(128,4,0);light=RGB(248,32,8);}
}
static void remember_track(uint32_t now,int force){
 if(force)save_pending=1;
 if(ack_request!=request)return;
 uint32_t t=actual;
 if(t>=BANK_COUNT)return;
 uint32_t state=t|(vivid?LOTUS_GLO_BIT:0u);
 uint32_t p=params;
 if(state!=observed_state||p!=observed_fx){observed_state=state;observed_fx=p;changed_at=now;}
 if(state==saved_state&&p==saved_fx){save_pending=0;return;}
 if(!force&&save_failed&&now-save_attempt<5000u)return;
 if(!save_pending&&now-changed_at<350u)return;
 uint32_t record[3]={LOTUS_TRACK_MAGIC,state,p};save_attempt=now;
 if(settings_save(record,sizeof record)==0){saved_state=state;saved_fx=p;save_failed=0;save_pending=0;}
 else save_failed=1;
}
void setup(void){
 ready=0;
 uint32_t record[3]={0,0,LOTUS_DEFAULT_FX};
 saved_state=0;saved_fx=LOTUS_DEFAULT_FX;observed_state=observed_fx=~0u;save_failed=save_pending=0;
 if(settings_load(record,sizeof record)==0&&record[0]==LOTUS_TRACK_MAGIC&&state_valid(record[1])&&fx_valid(record[2])){saved_state=record[1];saved_fx=record[2];}
 vivid=!!(saved_state&LOTUS_GLO_BIT);palette();led_button(BTN_GLO,vivid);
 for(unsigned i=0;i<4;i++)ui_fx[i]=(saved_fx>>(8*i))&255u;
 params=saved_fx;seen=~0u;ack_request=~0u;ui_play=playing_request=1;ui_repeat=repeat_request=0;actual=saved_state&63u;progress=level=0;select_track(saved_state&63u);static_screen();
 last_req=last_params=last_play=last_repeat=last_prog=last_level=~0u;draw();ready=1;
}
void loop(void){if(ack_request==request)ui_track=actual;int32_t delta=encoder(ENC_SELECT)+encoder(ENC_PRESETS)+encoder(ENC_ALGORITHM);if(button_pressed(BTN_OCT_UP))delta++;if(button_pressed(BTN_OCT_DOWN))delta--;if(delta)select_track((int32_t)ui_track+delta);for(int k=0;k<KEY_COUNT;k++)if(key_pressed(k))select_track(k);
 if(button_pressed(BTN_PLAY)){ui_play^=1;playing_request=ui_play;}if(button_pressed(BTN_HOME)){ui_play=0;playing_request=0;select_track(ui_track);}if(button_pressed(BTN_REC))select_track(ui_track);if(button_pressed(BTN_SEQ)){ui_repeat^=1;repeat_request=ui_repeat;}
 int preset_changed=0;
 if(button_pressed(BTN_FX)){for(int i=0;i<4;i++)ui_fx[i]=0;preset_changed=1;}
 if(button_pressed(BTN_SEL)){ui_fx[0]=25;ui_fx[1]=30;ui_fx[2]=12;ui_fx[3]=15;preset_changed=1;}
 if(button_pressed(BTN_ENV)){ui_fx[0]=65;ui_fx[1]=65;ui_fx[2]=36;ui_fx[3]=20;preset_changed=1;}
 uint32_t now=millis();
 for(int i=0;i<4;i++)ui_fx[i]=(uint32_t)clamp((int32_t)ui_fx[i]+accelerated(&fx_accel[i],encoder(ENC_KNOB1+i),now),0,100);
 params=ui_fx[0]|(ui_fx[1]<<8)|(ui_fx[2]<<16)|(ui_fx[3]<<24);
 int glo_changed=button_pressed(BTN_GLO);
 if(glo_changed){vivid^=1;palette();static_screen();last_req=last_params=last_play=last_repeat=last_prog=last_level=~0u;led_button(BTN_GLO,vivid);draw();}
 int save_pressed=button_pressed(BTN_SAVE);
 remember_track(now,glo_changed||preset_changed||save_pressed);
 if(now-last_draw>=100){last_draw=now;draw();}}
static void begin(uint32_t t){track=t%BANK_COUNT;decoder_start(&dec,track);position=0;phase=0;a=decoder_sample(&dec);b=tracks[track].samples>1?decoder_sample(&dec):a;fade=0;actual=track;progress=0;}
static int32_t abs32(int32_t x){return x<0?-x:x;}
static int32_t fx(int32_t x,uint32_t p){
 int32_t drive=p&127,tone=(p>>8)&127,noise=(p>>16)&127,room=(p>>24)&127;
 env+=(abs32(x)-env)/256;int32_t ceiling=30000-drive*215-env*drive/1200;if(ceiling<3000)ceiling=3000;
 int32_t hot=x*(100+drive*8)/100;int32_t clipped=clamp(hot,-ceiling,ceiling*85/100);
 x=(x*(100-drive)+clipped*drive)/100;
 rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;int32_t w=(int32_t)(rng&65535)-32768;noise_lp+=(w-noise_lp)/8;
 x+=(w-noise_lp)*noise/700; if((rng&2047)==0)x+=((rng&2048)?1:-1)*noise*40;
 /* TONE v0.3.2: two high-pass stages, after drive/noise. */
 int32_t cutoff=180+tone*157/10;
 int32_t omega=cutoff*6283/1000;
 int32_t alpha=omega*256/(SAMPLE_RATE+omega);
 int32_t xq=x*256;
 tone_low+=(int32_t)(((int64_t)(xq-tone_low)*alpha)/256);
 int32_t h1=xq-tone_low;
 tone_mid+=(int32_t)(((int64_t)(h1-tone_mid)*alpha)/256);
 int32_t h2=(h1-tone_mid)/256;
 int32_t mix=tone*(200-tone)/100;
 int32_t shaped=(x*(100-mix)+h2*mix)/100;
 tone_in+=(abs32(x)*256-tone_in)/1024;
 tone_out+=(abs32(shaped)*256-tone_out)/1024;
 if((++tone_clock&63u)==0){
   int32_t target=tone?clamp((tone_in/256+8)*256/(tone_out/256+8),128,2048):256;
   tone_gain+=(target-tone_gain)/4;
 }
 if(tone)x=clamp(shaped*tone_gain/256,-30000,30000);
 int32_t d1=room1[r1],d2=room2[r2];
 uint32_t e1=r1+ROOM_N1-SAMPLE_RATE*13u/1000u;
 uint32_t e2=r2+ROOM_N2-SAMPLE_RATE*23u/1000u;
 if(e1>=ROOM_N1)e1-=ROOM_N1;if(e2>=ROOM_N2)e2-=ROOM_N2;
 int32_t early=(room1[e1]+room2[e2])/2;
 room_lp1+=(d1-room_lp1)*100/256;room_lp2+=(d2-room_lp2)*100/256;
 int32_t fb=room?70+room*150/100:0;
 int32_t f1=(room_lp1+room_lp2)*181/256;
 int32_t f2=(room_lp1-room_lp2)*181/256;
 room1[r1]=(int16_t)clamp(x*3/5+f1*fb/256,-32767,32767);
 room2[r2]=(int16_t)clamp(x*3/5+f2*fb/256,-32767,32767);
 if(++r1==ROOM_N1)r1=0;if(++r2==ROOM_N2)r2=0;
 int32_t wet=(d1+d2)/2+early/2;
 int32_t ap=room_ap[rap],diff=ap-wet/2;
 room_ap[rap]=(int16_t)clamp(wet+diff/2,-32767,32767);
 if(++rap==ROOM_AP)rap=0;
 if(room)x=(x*(100-room*60/100)+diff*room*95/100)/100;
 return clamp(x,-30000,30000);
}
void audio(int32_t *out,uint32_t frames){if(!ready)return;uint32_t req=request,p=params;if(req!=seen){seen=req;reset_fx();begin(req&255u);ack_request=req;}if(playing&&!playing_request)reset_fx();playing=playing_request;if(!playing){level=0;progress=position*255u/tracks[track].samples;return;}int32_t peak=0;
 for(uint32_t i=0;i<frames;i++){int32_t x=0;if(playing){x=a+(b-a)*(int32_t)(phase*256u/SAMPLE_RATE)/256;int32_t g=fade<220?fade:220;uint32_t rem=tracks[track].samples-position;if(rem<30&&g>(int32_t)(rem*220/30))g=(int32_t)(rem*220/30);if(fade<220)fade++;x=x*g/220;phase+=BANK_RATE;if(phase>=SAMPLE_RATE){phase-=SAMPLE_RATE;position++;a=b;if(position+1<tracks[track].samples)b=decoder_sample(&dec);else b=a;if(position>=tracks[track].samples){begin(repeat_request?(track+1)%BANK_COUNT:track);}}
  x=fx(x,p);if(abs32(x)>peak)peak=abs32(x);}
  out[2*i]+=x/2;out[2*i+1]+=x/2;}
 progress=position*255u/tracks[track].samples;level=(uint32_t)peak*255u/30000u;}
