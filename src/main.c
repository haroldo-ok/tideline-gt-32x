/* TIDELINE GT - an original coastal racer for the Sega Master System */
#include "SMSlib.h"
#include <string.h>
#include "../gen/data.h"
typedef unsigned char u8;typedef unsigned int u16;typedef signed char s8;typedef int s16;
__sfr __at 0x7F PSG;

/* ---- video stream (video.s) */
u8 ram_code[112];u8 up_buf[1040];u8 combo_tab[2048];u8 cur_bank;u16 cur_ptr;
u16 mul8(u8 a,u8 b);void video_init(void);void video_upload(void);void video_commit(void);

/* ---- sound: register-log music + engine + effects, all from one line interrupt */
volatile u8 vb;static u8 mus_bank;static const u8*mus_ptr;static const u8*mus_start;u8 mus_on;
volatile u8 eng_on;volatile u16 eng_per;u8 sfx,sfx_t,sfx_new;u8 bleep,bleep_t;
enum{SFX_NONE,SFX_SKID,SFX_HIT,SFX_ROUGH};
static void frame_isr(void){vb++;}
static void line_isr(void){
  if(mus_on){SMS_saveROMBank();SMS_mapROMBank(mus_bank);
    {u8 n=*mus_ptr,mute=0;if(n>=0xFE){if(n==0xFF){mus_ptr=mus_start;n=*mus_ptr;}else{mus_on=0;n=0;PSG=0x9F;PSG=0xBF;PSG=0xDF;PSG=0xFF;}}
    if(mus_on){mus_ptr++;while(n--){u8 b=*mus_ptr++;if(b&0x80){u8 c=b&0x60;mute=(c==0x40&&eng_on)||(c==0x60&&sfx_t)||(c==0&&bleep_t);}if(!mute)PSG=b;}}}
    SMS_restoreROMBank();}
  if(eng_on){PSG=0xC0|(eng_per&15);PSG=(eng_per>>4)&63;PSG=0xDA;}
  if(sfx_t){if(sfx_new){sfx_new=0;PSG=sfx==SFX_HIT?0xE6:sfx==SFX_SKID?0xE4:0xE5;}sfx_t--;
    PSG=0xF0|(sfx_t?(sfx==SFX_HIT?(u8)(15-(sfx_t>>1)>1?14-(sfx_t>>1):2):9):15);}
  if(bleep_t){bleep_t--;PSG=0x80;PSG=bleep;PSG=bleep_t?0x92:0x9F;}
}
static void quiet(void){PSG=0x9F;PSG=0xBF;PSG=0xDF;PSG=0xFF;}
static void play(u8 n){__asm__("di");mus_bank=song_bank[n];mus_ptr=mus_start=(const u8*)song_ptr[n];mus_on=1;quiet();__asm__("ei");}
static void fx(u8 k,u8 t){if(sfx_t&&sfx==SFX_HIT&&k!=SFX_HIT)return;if(sfx!=k||!sfx_t)sfx_new=1;sfx=k;sfx_t=t;}
static void beep(u8 p,u8 t){bleep=p;bleep_t=t;}

/* ---- text: font lives in tiles 256..295 */
#define FT 256
static u16 glyph(char c){if(c>='A'&&c<='Z')return FT+c-'A';if(c>='0'&&c<='9')return FT+26+c-'0';if(c=='!')return FT+37;if(c=='/')return FT+38;if(c=='-')return FT+39;return FT+36;}
static void text(u8 x,u8 y,const char*s){SMS_setNextTileatXY(x,y);while(*s)SMS_setTile(glyph(*s++));}
static u8 slen(const char*s){u8 n=0;while(s[n])n++;return n;}
static void ctext(u8 y,const char*s){text(16-(slen(s)>>1),y,s);}
static void fill(u8 x,u8 y,u8 n){SMS_setNextTileatXY(x,y);while(n--)SMS_setTile(FT+36);}
static char nb[7];
static const u16 p10[5]={10000,1000,100,10,1};
static void num(u16 v,u8 w){char*d=nb;const u16*p=p10+(5-w);do{u16 t=*p++;u8 c='0';while(v>=t){v-=t;c++;}*d++=c;}while(--w);*d=0;}

/* ---- game state (globals so the test harness can read them) */
u8 state,leg,stage,clip;u16 pos;u16 posf;u16 speed;s16 carx;s8 steer;u8 pose,poseshown,pool,drift,offroad,finished;
u8 timer,timer_f;u16 score;u8 score_f;u8 boost,shake,ticks,overs,close_calls,hits,late,demo;u16 total_t;u8 route[4];u8 keys,okeys;u8 slowmax;u16 loops;s16 lane;u8 demo_route;
u8 msg_t;static const char*msg_s;static u8 msg_dirty;
#define TN 3
typedef struct{s16 d;s16 x;u8 v;u8 kind;u8 vis;s8 lx;s16 px;u8 py,phw;}Tr;Tr tr[TN];
u8 rec[64];static u8 seed=77;
static u8 rnd(void){seed=(seed>>1)^((seed&1)?0xB8:0);return seed;}
static const Clip*C;
static void addscore(u16 n){u16 o=score;score+=n;if(score<o)score=65535;}
static void say(const char*s,u8 t){msg_s=s;msg_t=t;msg_dirty=1;}
static void readrec(void){u16 p=pos;u16 off=(u16)(C->tptr-0x8000)+((p&255)<<6);u8 b=C->tbank+(u8)(p>>8);
  /* records are 64 bytes: 256 per bank; the clip may start mid-bank */
  if(off>=0x4000){off-=0x4000;b++;}SMS_mapROMBank(b);memcpy(rec,(const u8*)(0x8000+off),60);}
static void setclip(u8 n){clip=n;C=&clips[stage][n];cur_bank=C->bank;cur_ptr=C->ptr;pos=0;}

static void setpal(const u8*p){SMS_loadBGPalette(p);}
static u8 black[16];
static void enter_stage(u8 s,u8 hud){const u8*q;u16 i;stage=s;setclip(0);
  SMS_waitForVBlank();setpal(black);
  SMS_mapROMBank(combo_bank[s]);q=(const u8*)combo_ptr[s];for(i=0;i<2048;i++)combo_tab[i]=q[i];
  readrec();video_upload();SMS_waitForVBlank();video_commit();(void)hud;
  SMS_waitForVBlank();setpal(bgpal+((u16)s<<4));}

static void load_common(void){SMS_mapROMBank(FONT_BANK);SMS_loadTiles(FONT,FT,40*32);
  SMS_mapROMBank(TRAF_BANK);SMS_loadTiles(TRAF,296,100*32);SMS_mapROMBank(SMOKE_BANK);SMS_loadTiles(SMOKE,436,4*32);SMS_loadSpritePalette(sprpal);}
static void hero_load(u8 p,u8 pl){SMS_mapROMBank(HERO_BANK);SMS_loadTiles(HERO+(u16)p*640,pl?416:396,640);}

static void hero_part(u8 p,u8 pl,u8 h){SMS_mapROMBank(HERO_BANK);SMS_loadTiles(HERO+(u16)p*640+(u16)h*160,(pl?416:396)+h*5,160);}
static void newcar(Tr*t,s16 d){t->d=d;{u8 q=rnd()&63;s8 l=q<21?-1:q<42?0:1;t->lx=l<0?-42:l?42:0;t->x=l<0?-1330:l?1330:0;}t->v=96+(rnd()&63);t->kind=rnd()&1;t->vis=0;}

/* ---- projection of a point d (1/128 m) ahead of the camera, lateral x (2048 = 5 m) */
static s16 px;static u8 py,phw;
static void side(s8 x,u8 h){u16 t; /* x in units where 64 = road edge */
  if(x<0){t=mul8(-x,h);t<<=2;px-=t>>8;}else{t=mul8(x,h);t<<=2;px+=t>>8;}}
static u8 project(s16 d,s8 x){u8 m,i,f;const u8*r;s16 a,b;u8 h;
  if(d<8192)m=depth_lo[(u8)(d>>5)];else m=depth_hi[(u8)(d>>7)];
  i=(m>>2)&0x3C;f=m<<4;r=rec+i;if(!r[2]||!r[6])return 0;
  a=r[0]|(r[1]<<8);b=r[4]|(r[5]<<8);
  px=a;py=r[2];h=r[3];
  if(f){b-=a;if(b<0){b=-b;px-=(u8)(mul8(b>255?255:(u8)b,f)>>8);}else px+=(u8)(mul8(b>255?255:(u8)b,f)>>8);
    py-=(u8)(mul8(r[2]-r[6],f)>>8);h-=(u8)(mul8(r[3]-r[7],f)>>8);}
  phw=h;
  side(x,h);return 1;}
static const u8 tw[5]={2,2,3,4,5},th[5]={1,1,1,2,2},tt[5]={0,4,8,14,30};
static u8 sprn;
static void put_traffic(Tr*t){u8 s,w,h,c,r,tile;s16 x;u8 y;
  if(t->d<1150)return;
  if(t->d<4500||!t->vis||((ticks^(t->x>0?1:0))&1)){if(!project(t->d,t->lx)){t->vis=0;return;}t->vis=1;t->px=px;t->py=py;t->phw=phw;}
  else{px=t->px;py=t->py;phw=t->phw;}
  s=phw<26?0:phw<37?1:phw<50?2:phw<64?3:4;w=tw[s];h=th[s];tile=40+tt[s]+(t->kind?50:0);
  x=px-(w<<2);y=py-(h<<4)+2;if(y>176)return;
  if(x>=0&&x<249-(w<<3)){u8 bx=(u8)x;do{c=w;do{SMS_addSprite(bx,y,tile);bx+=8;tile+=2;}while(--c);bx=(u8)x;y+=16;}while(--h);return;}
  for(r=0;r<h;r++){for(c=0;c<w;c++){if(x>=0&&x<249)SMS_addSprite((u8)x,y,tile);x+=8;tile+=2;}x-=w<<3;y+=16;}}

static void build_sprites(void){u8 i,y,r,c,t;s16 x,b;static u8 order[TN];if(!ticks||order[0]==order[1]){order[0]=0;order[1]=1;order[2]=2;}
  SMS_initSprites();
  px=rec[16]|(rec[17]<<8);side((s8)(carx/32),rec[19]);x=px;
  y=rec[18]-29;if(shake)y+=(ticks&1)?1:-1;else if(offroad&&(ticks&2))y--;
  t=pool?160:140;b=x-20;
  for(r=0;r<2;r++){for(c=0;c<5;c++){if(b>=0&&b<249)SMS_addSprite((u8)b,y,t);b+=8;t+=2;}b-=40;y+=16;}
  if((drift||(offroad&&speed>8192))&&(ticks&1)){y-=12;b=x-18+(ticks&2);if(b>=0&&b<249)SMS_addSprite((u8)b,y,180+(ticks&2));b=x+10;if(b>=0&&b<249)SMS_addSprite((u8)b,y,182-(ticks&2));}
  /* nearest first, so it wins the 8-per-line limit */
  /* one bubble step per tick keeps three cars sorted well enough */
  i=ticks&1;if(tr[order[i+1]].d<tr[order[i]].d){r=order[i];order[i]=order[i+1];order[i+1]=r;}
  for(i=0;i<TN;i++)put_traffic(&tr[order[i]]);
  SMS_finalizeSprites();}

static u8 hudp;
static void hud(void){ /* one field per tick keeps the VBlank budget flat */
  switch(hudp){case 0:num(timer,2);text(6,0,nb);break;case 1:num(score,5);text(15,0,nb);break;
   case 2:break;
   case 3:if(msg_dirty){msg_dirty=0;fill(2,2,28);if(msg_t){ctext(2,msg_s);}}break;}
  if(++hudp>3)hudp=0;}
static u8 kmh_n[4];
static void hud_static(void){text(1,0,"TIME");text(9,0,"SCORE");text(28,0,"KPH");fill(21,0,4);fill(0,1,32);fill(0,2,32);}

/* ---- simulation: one tick = 1/30 s */
static void sim(void){u8 i,v8,maxv,dir;s16 dx,push,lim;s8 want=0,k;u16 v2;
  ticks++;v8=speed>>8;
  dir=0;if(keys&PORT_A_KEY_LEFT){want=-16;dir=1;}else if(keys&PORT_A_KEY_RIGHT){want=16;dir=2;}
  if(demo){s16 goal=lane,g2;u8 j,bad;k=(s8)rec[56];
    if(!clip&&stage<5&&pos+90>C->n)goal=(demo_route>>leg)&1?1330:-1330;
    else for(j=0;j<3;j++){bad=0;for(i=0;i<TN;i++){g2=tr[i].x-goal;if(g2<0)g2=-g2;if(g2<800&&tr[i].d>1300&&tr[i].d<7500&&tr[i].v<v8+20)bad=1;}if(!bad)break;goal=goal==0?1330:goal>0?-1330:0;}
    lane=goal;dx=goal-carx;dx+=(s16)k<<4;want=dx>200?16:dx<-200?-16:0;keys=PORT_A_KEY_1;}
  if(steer<want){steer+=4;if(steer>want)steer=want;}else if(steer>want){steer-=4;if(steer<want)steer=want;}
  /* drive */
  maxv=boost?254:236;if(boost)boost--;
  if(finished){if(speed>1500)speed-=420;else speed=0;}
  else if(keys&PORT_A_KEY_2){speed=speed>900?speed-900:0;
     if(v8>140&&want&&!drift&&!offroad){drift=want>0?2:1;say("DRIFT",20);}}
  else if((keys&PORT_A_KEY_1)&&timer){if(v8<maxv)speed+=v8<90?560:v8<160?400:v8<215?210:boost?260:110;else if(v8>maxv)speed-=80;}
  else speed=speed>240?speed-240:0;
  if(drift){if(v8<110||offroad||(drift==2&&want<=0)||(drift==1&&want>=0))drift=0;else{fx(SFX_SKID,3);if(speed>20)speed-=36;addscore(2);}}
  v8=speed>>8;
  /* steering against the push of the bend */
  k=(s8)rec[56];v2=mul8(v8,v8)>>8;push=mul8(k<0?-k:k,(u8)v2)>>8;if(k<0)push=-push;push+=push>>1;if(drift)push>>=1;
  dx=mul8(steer<0?-steer:steer,v8>130?130:v8);if(steer<0)dx=-dx;dx>>=5;dx+=dx>>2;if(drift)dx+=dx>>2;
  carx+=dx-push;
  lim=mul8(rec[58],25);if(carx>lim||carx<-lim){offroad=1;if(speed>26000)speed-=900;if(speed>6000)fx(SFX_ROUGH,3);}else offroad=0;
  lim+=420;if(lim>4000)lim=4000;if(carx>lim)carx=lim;if(carx<-lim)carx=-lim;
  /* pose follows steering, drift adds angle */
  i=9;{s8 p=steer>>3;if(drift)p=drift==2?4:-4;if(p<-4)p=-4;p+=4;if(pose<(u8)p)pose++;else if(pose>(u8)p)pose--;}
  if(shake)shake--;
  /* traffic */
  for(i=0;i<TN;i++){Tr*t=&tr[i];s16 dv=(s16)v8-(s16)t->v,o=t->d;t->d-=dv+(dv>>3);
    if(t->d<640||t->d>19000){if(finished||(!clip&&pos+150>C->n&&stage<5))t->d=19000;else newcar(t,15000+((s16)rnd()<<3));continue;}
    dx=carx-t->x;if(dx<0)dx=-dx;
    if(o>1600&&t->d<=2050&&t->d>1250&&dx<700){ /* contact */
      if(o>1950){speed=(u16)(t->v-30)<<8;t->d=2150;hits++;shake=10;boost=0;drift=0;fx(SFX_HIT,24);say("WATCH IT!",30);}
      else carx+=carx>t->x?160:-160;}
    else if(o>1600&&t->d<=1600&&dx<1250){close_calls++;boost=45;addscore(100);beep(6,5);say("CLOSE CALL! BOOST",30);}
    else if(o>1600&&t->d<=1600){overs++;addscore(20);}
  }
  posf+=v8;if(speed)addscore(v8>>7);
}
static u16 mainloop_v0;
static u8 last_vb;
static void tick_clock(u8 dv){if(finished||!speed&&!timer)return;while(dv--){total_t++;if(++timer_f>=60){timer_f=0;if(timer){timer--;if(timer&&timer<6)beep(10,4);if(!timer)say("OUT OF TIME",120);}}}}
static u8 speed_seq;
/* returns 0 = keep going, 1 = tunnel (next leg), 2 = finished */
static u8 advance(void){if(posf<256)return 0;posf-=256;
  if(pos+1>=C->n){posf=0;if(clip)return 1;if(stage>=5)return 2;
    route[leg]=carx>0;setclip(carx>0?2:1);readrec();video_upload();return 3;}
  pos++;readrec();video_upload();return 3;}

static u8 play_step(void){u8 r,dv;static u8 pend;loops++;
  okeys=keys;keys=SMS_getKeysStatus();
  if(SMS_queryPauseRequested()){SMS_resetPauseRequest();mus_on=0;eng_on=0;quiet();SMS_waitForVBlank();ctext(2,"PAUSED");
    while(!SMS_queryPauseRequested())SMS_waitForVBlank();SMS_resetPauseRequest();SMS_waitForVBlank();fill(2,2,28);mus_on=1;eng_on=1;last_vb=vb;}
  sim();
  r=advance();
  if(!finished&&stage>=5&&pos>=clips[stage][0].n-64){finished=1;addscore((u16)timer*50);say("FINISH!",200);fx(SFX_SKID,20);}
  if(msg_t&&!--msg_t)msg_dirty=1;
  {u8 want=pose+((keys&PORT_A_KEY_2)||finished?9:0);static u8 half,loading;if(half){hero_part(loading,pool^1,half);if(++half==4){half=0;pool^=1;poseshown=loading;}}else if(want!=poseshown){loading=want;hero_part(want,pool^1,0);half=1;}}
  build_sprites();
  {u8 v=speed>>8,g;u16 t;kmh_n[0]=0;if((ticks&3)==1){t=(u16)v+(v>>3);num(t,3);}
   g=v<50?v:v<95?v-32:v<145?v-68:v<195?v-108:v-148;eng_per=900-(u16)g*7;if(finished)eng_per=900-v;}
  pend=r==3;
  dv=vb-last_vb;if(dv>1)late=dv;else late=0;
  while((u8)(vb-last_vb)<1){} /* at least one frame of work done */
  SMS_waitForVBlank();UNSAFE_SMS_copySpritestoSAT();
  if(pend)video_commit();
  dv=vb-last_vb;last_vb=vb;if(dv>slowmax)slowmax=dv;tick_clock(dv);
  return r;}
static void hud_after(void){ /* runs early in the visible frame; the rows it touches are redrawn next frame */
  if((ticks&3)==1)text(24,0,nb);else if(!(ticks&1))hud();}

static void sprites_off(void){SMS_initSprites();SMS_finalizeSprites();SMS_waitForVBlank();UNSAFE_SMS_copySpritestoSAT();}

static void title_screen(void){u16 i;const u8*m;u8 t=0;
  eng_on=0;SMS_displayOff();SMS_mapROMBank(TITLE_A_BANK);SMS_loadTiles(TITLE_A,0,TITLE_NA*32);SMS_mapROMBank(TITLE_B_BANK);SMS_loadTiles(TITLE_B,296,TITLE_NB*32);
  SMS_mapROMBank(FONT_BANK);SMS_loadTiles(FONT,FT,1280);
  SMS_mapROMBank(TITLE_MAP_BANK);m=TITLE_MAP;SMS_setNextTileatXY(0,0);for(i=0;i<768;i++){SMS_setTile(m[0]|(m[1]<<8));m+=2;}
  sprites_off();SMS_loadBGPalette(titlepal);SMS_displayOn();play(0);}
static void title_loop(void){u8 k,t=0;u16 idle=0;SMS_waitForVBlank();
  for(;;){SMS_waitForVBlank();if(!(t&31)){if(t&32)ctext(1,"                ");else ctext(1,"PRESS BUTTON 1");}t++;rnd();
    k=SMS_getKeysStatus();if(t>8||idle)if(k&PORT_A_KEY_1){demo=0;break;}
    if(++idle>1500){demo=1;demo_route=rnd();break;}}}

static void race(void){u8 r,i;
  SMS_displayOff();load_common();hero_load(4,0);for(i=0;i<24;i++)fill(0,i,32);
  leg=0;posf=0;speed=0;carx=0;steer=0;pose=4;poseshown=4;pool=0;drift=0;offroad=0;finished=0;timer=46;timer_f=0;score=0;boost=0;shake=0;overs=0;close_calls=0;hits=0;total_t=0;msg_t=0;msg_dirty=0;slowmax=0;ticks=0;loops=0;lane=0;
  for(i=0;i<TN;i++)newcar(&tr[i],7000+i*4500);
  hud_static();enter_stage(0,1);SMS_loadSpritePalette(sprpal);build_sprites();SMS_waitForVBlank();UNSAFE_SMS_copySpritestoSAT();SMS_displayOn();
  play(1);eng_per=900;eng_on=1;
  if(!demo){static const char*const cd[3]={"3","2","1"};ctext(1,stage_name[0]);
    for(i=0;i<3;i++){SMS_waitForVBlank();ctext(2,cd[i]);beep(14,8);for(r=0;r<40;r++)SMS_waitForVBlank();}SMS_waitForVBlank();beep(7,20);say("GO!",30);}
  else ctext(1,"DEMO - PRESS 1");
  last_vb=vb;state=2;
  for(;;){r=play_step();hud_after();
    if(demo&&(SMS_getKeysStatus()&PORT_A_KEY_1)){state=0;return;}
    if(r==1){ /* tunnel: black, next leg */
      leg++;{u8 b=(leg<<1)-1+(clip==2);enter_stage(b,1);}
      timer+=leg==3?28:25;if(timer>99)timer=99;for(i=0;i<TN;i++)newcar(&tr[i],9000+i*4000);
      SMS_waitForVBlank();fill(0,1,32);ctext(1,stage_name[stage]);say("CHECKPOINT! TIME EXTENDED",60);beep(5,16);last_vb=vb;
      if(leg==2)play(2);}
    if(r==2||(finished&&!speed)){state=3;break;}
    if(!timer&&!speed){state=4;break;}
  }}
static void results(void){u8 y,t;SMS_waitForVBlank();eng_on=0;sprites_off();title_screen();state=5;
  SMS_waitForVBlank();for(y=0;y<13;y++){SMS_waitForVBlank();fill(0,y,32);}
  /* two endings: dawn over the pass, or neon dusk */
  if(finished){play(3);ctext(1,stage==5?"AURORA PASS CONQUERED":"LANTERN CAUSEWAY CONQUERED");
    if(stage==5){SMS_waitForVBlank();SMS_setBGPaletteColor(13,RGB(3,3,3));SMS_setBGPaletteColor(11,RGB(2,3,3));SMS_setBGPaletteColor(10,RGB(2,2,3));}
    else{SMS_waitForVBlank();SMS_setBGPaletteColor(13,RGB(3,0,2));SMS_setBGPaletteColor(2,RGB(1,0,1));SMS_setBGPaletteColor(9,RGB(1,0,2));SMS_setBGPaletteColor(11,RGB(0,1,1));}}
  else ctext(1,"OUT OF TIME - TRY AGAIN");
  SMS_waitForVBlank();text(6,3,"SCORE");num(score,5);text(21,3,nb);
  SMS_waitForVBlank();text(6,4,"DRIVE TIME");num(total_t/60,3);text(23,4,nb);
  SMS_waitForVBlank();text(6,5,"OVERTAKES");num(overs+close_calls,3);text(23,5,nb);
  SMS_waitForVBlank();text(6,6,"CLOSE CALLS");num(close_calls,3);text(23,6,nb);
  SMS_waitForVBlank();text(6,7,"BUMPS");num(hits,3);text(23,7,nb);
  SMS_waitForVBlank();ctext(9,"PRESS BUTTON 1");
  for(t=0;t<60;t++)SMS_waitForVBlank();
  while(SMS_getKeysStatus()&PORT_A_KEY_1)SMS_waitForVBlank();
  while(!(SMS_getKeysStatus()&PORT_A_KEY_1))SMS_waitForVBlank();
  while(SMS_getKeysStatus()&PORT_A_KEY_1)SMS_waitForVBlank();}
void main(void){
  SMS_useFirstHalfTilesforSprites(0);SMS_setSpriteMode(SPRITEMODE_TALL);SMS_setBackdropColor(0);
  video_init();quiet();
  SMS_setFrameInterruptHandler(frame_isr);SMS_setLineInterruptHandler(line_isr);SMS_setLineCounter(150);SMS_enableLineInterrupt();
  for(;;){state=0;title_screen();state=1;title_loop();race();if(state)results();}
}
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(1,0,"Claude","Tideline GT","Original prerendered 3D coastal racer");
