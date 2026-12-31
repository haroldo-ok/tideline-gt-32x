/* Tideline GT 32X: two-CPU frame loop.
   While the slave fills frame N, the master runs the rules and builds the polygon list for N+1, then joins the fill. */
#include "mars.h"
#include "../core/game.h"
Shared shared_ __attribute__((aligned(16)));
u32 keep_data=0x54475458;                       /* .data must never be empty */
static Game snap[2];static u8 save[SAVESZ];static u16 tel;
/* ---- fill: bands meet in the middle; doing the same band twice is harmless, missing one is impossible */
void bands(int slave){volatile Shared*h=SHR;const DList*L=h->list;int y;
  while((FBCTL&1)!=(u32)h->page);
  if(slave)for(;;){y=h->srow;if(y>=h->mrow)break;h->srow=y+1;fill_band(L,FBPIX,SW,y);}
  else{h->joined=1;for(;;){y=h->mrow-1;if(y<h->srow)break;h->mrow=y;fill_band(L,FBPIX,SW,y);}}}
static void loadpal(const u8*p){int i;while(!(FBCTL&0x2000));for(i=0;i<256;i++,p+=3)CRAM[i]=(p[0]>>3)|(p[1]>>3)<<5|(p[2]>>3)<<10;}
static void loadpaint(const u8*p){int i;for(i=0;i<4;i++,p+=3)CRAM[202+i*16]=(p[0]>>3)|(p[1]>>3)<<5|(p[2]>>3)<<10;}   /* the player's colours */
void slave_main(void){volatile Shared*h=SHR;u32 seq=0;R8(0x20004001)=0;while(h->ready!=1);sound_start();
  for(;;){u32 s;while((s=h->seq)==seq);seq=s;PURGE();while((FBCTL&1)!=(u32)h->page);if(h->pal){loadpal((const u8*)h->pal);loadpaint((const u8*)h->paint);}bands(1);if(!h->joined){game_hud((const Game*)h->snap,FBPIX,SW);h->hud=1;}h->done=seq;}}
/* If the master is still building when the slave runs out of bands, the slave draws the HUD too. 'joined' goes up before the
   master looks for a band, so once the slave has seen it down, no band can land on top of the HUD. */
/* ---- 68000 service: COMM0 = command, cleared when done */
static u16 md(int cmd,int par){COMM(2)=par;COMM(0)=cmd;while(COMM(0));return COMM(2);}
static void save_out(void){int i;save_export(save);for(i=0;i<SAVESZ/2;i++)md(0x300+i,save[i*2]<<8|save[i*2+1]);}
static void save_in(void){int i;for(i=0;i<SAVESZ/2;i++){u16 v=md(0x200+i,0);save[i*2]=v>>8;save[i*2+1]=v;}if(!save_import(save))save_out();}
static void sounds(void){static u8 qs,qx,qb,pz;static int skid,rough;volatile Shared*h=SHR;int v=G.speed>>8;
  if(G.song_seq!=qs){qs=G.song_seq;md(G.song<0?0x1FF:0x100+G.song,0);}
  if(G.paused!=pz){pz=G.paused;md(0x400+pz,0);}
  if(skid)skid--;if(rough)rough--;
  if(G.sfx_seq!=qx){qx=G.sfx_seq;if(G.sfx==SFX_HIT)h->hit++;else if(G.sfx==SFX_SKID)skid=4;else if(G.sfx==SFX_ROUGH)rough=4;}
  if(G.beep_seq!=qb){qb=G.beep_seq;h->beep_len=G.beep_t*368;h->beep_inc=DIV(1361700000,G.beep_p?G.beep_p:1);h->beep++;}
  h->inc=DIV(111861*8,G.eng_per)*(195225/8*1);   /* Hz -> 32-bit phase step at 22 kHz */
  h->evol=G.eng_on?17+(v>>4)+((G.keys&(K_B|K_C|K_UP))||G.demo?9:0):0;
  h->skid=skid&&!G.paused?44:0;h->rough=rough&&!G.paused?32:0;h->boost=G.boost&&G.eng_on?52:0;
  {int p=G.eng_on&&G.state==S_RACE?(v>60?G.pass_vol:0):0;h->passl=G.pass_pan<0?p:p>>2;h->passr=G.pass_pan<0?p>>2:p;}}
int main(void){volatile Shared*h=SHR;int i,k,b=0,first=1,acc=0,curpal=0,lastkey=0,step5,page,slow=0;u16 last,pad=0;u32 seq=0;
  for(i=0;i<3000000&&R32(0x20004024)!=0x535F4F4B;i++);            /* let the slave check in: S_OK */
  INTMSK=0;R32(0x20004020)=0x47544D21;                             /* GTM! */
  while((COMM(12)&0xFFFE)!=0x4754);step5=COMM(12)&1?6:5;COMM(0)=0;                               /* the 68000 has handed over the 32X VDP */
  DISPMODE=0;while(!(FBCTL&0x8000));
  for(k=0;k<2;k++){for(i=0;i<256;i++)FB16[i]=0x100+(i<SH?i*(SW/2):0);{volatile u32*w=(volatile u32*)FBPIX;for(i=0;i<SW*SH/4;i++)w[i]=0x08080808;}
    page=(FBCTL&1)^1;FBCTL=page;while((FBCTL&1)!=(u32)page);}
  loadpal(game_palette(0));loadpaint(car_paint(0));DISPMODE=0x0081;
  h->ready=1;game_init();save_in();last=COMM(10);
  for(;;){DList*L=&dls[b],*F=&dls[b^1];u16 now=COMM(10);int dv=(u16)(now-last),n;last=now;
    /* kick the slave on the list built last time */
    if(!first){h->list=F;h->page=page;h->pal=0;if(lastkey!=curpal){h->paint=car_paint(lastkey>>8);h->pal=game_palette(lastkey&255);curpal=lastkey;}lastkey=F->theme|F->paint<<8;   /* colours change with the flip that shows the picture made for them */
      h->srow=0;h->mrow=NBAND;h->joined=h->hud=0;h->snap=&snap[b^1];h->seq=++seq;}
    acc+=dv*step5;if(acc>40)acc=40;pad=COMM(8);
    n=first?1:0;while(acc>=10){acc-=10;n++;}   /* 30 ticks a second on 60 and 50 Hz consoles alike */
    while(n--){game_tick(pad);sounds();}
    if(hi_dirty){hi_dirty=0;save_out();}
    dlp=L;game_view();L->paint=G.car;snap[b]=G;
    /* detail governor: hold the frame rate on slower silicon */
    {static int good,retry=400;if(dv>2){slow+=2;if(slow>14&&detail<(dv>3?3:2)){detail++;slow=0;if(good<90&&retry<6000)retry<<=1;good=0;}}   /* aim for 30 fps; back off retries that fail at once */
     else{if(slow)slow--;if(++good>retry&&detail){detail--;good=0;}}}
    if(!first){bands(0);while(h->done!=seq);
      if(!h->hud)game_hud(&snap[b^1],FBPIX,SW);page^=1;FBCTL=page;}
    first=0;b^=1;
    /* telemetry for the emulator tests */
    static const u8 order[6]={5,3,7,0,1,2},other[5]={4,6,8,9,10};
    switch(tel%7<6?order[tel%7]:other[tel/7%5]){case 8:COMM(14)=0x8000|G.mode<<10|G.level<<8|G.course<<4|G.car;break;case 9:COMM(14)=0x9000|G.gm<<10|G.gl<<8|G.cars<<4|G.best_combo;break;case 10:COMM(14)=0xA000|(ta[G.stage]>>4);break;case 0:COMM(14)=0x0000|G.state<<4|G.leg;break;case 1:COMM(14)=0x1000|G.stage<<4|G.clip;break;case 2:COMM(14)=0x2000|(G.speed>>8);break;case 3:COMM(14)=0x3000|(G.carx/4&0xFFF);break;
      case 4:COMM(14)=0x4000|G.timer<<1|G.finished;break;case 5:COMM(14)=0x5000|(seq&0xFFF);break;case 6:COMM(14)=0x6000|detail<<8|(h->blocks&255);break;case 7:{int q,bl=0;for(q=0;q<G.cars;q++){int e=G.tr[q].x-G.carx;if(G.tr[q].d>1500&&G.tr[q].d<6500&&e<850&&e>-850&&G.tr[q].v<(int)(G.speed>>8)+10)bl=1;}COMM(14)=0x7000|(L->np>>1)|bl<<11;}break;}
    tel++;
  }}
