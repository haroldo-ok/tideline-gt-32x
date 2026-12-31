/* stereo PWM synth on the slave SH-2: 22 kHz, SH-2 DMA channel 1 from two buffers. Runs in the DMA-end interrupt, so
   drawing on the same CPU is never in its way. No divides here: the foreground owns the divider. */
#include "mars.h"
#define N 368
#define MID 517
#define DRUMGAIN 26
static u32 buf[2][N] __attribute__((aligned(16)));static int cur;
static struct{u32 ph,ph2,lf,bph,sph,tph;s32 lp,nl,nr,rl,evol,skid,rough,boost,pl,pr,hit,thump,blen,binc;u32 hseq,bseq;}S={.lf=0x1ACE1};
#define DMA_SAR R32(0xFFFFFF90)
#define DMA_DAR R32(0xFFFFFF94)
#define DMA_TCR R32(0xFFFFFF98)
#define DMA_CHCR R32(0xFFFFFF9C)
#define GLIDE(a,b) a+=((b)-a)>>2
/* shifts the SH-2 can do natively, for values whose result fits 16 bits */
#define A8(x) ((s32)(s16)((u32)(x)>>8))
#define A4(x) ((s32)(s16)((u32)(x)>>4))
/* drum voices: 0 skins, 1 hats, 2 crash */
extern const s8 drum_pcm[];extern const u32 drum_tab[13][2];
static struct{const s8*p;s32 n,v;}V[3];static u16 dseen[2];
static void drums(void){int k;for(k=0;k<2;k++){u16 c=COMM(4+k*2);if(c!=dseen[k]){int d=c>>4&15,i=d<8?0:d==10?2:1;dseen[k]=c;V[i].p=drum_pcm+drum_tab[d][0];V[i].n=drum_tab[d][1];V[i].v=(c&15)*DRUMGAIN;}}}
#define VOICE(i,a,b) if(V[i].n>0){s32 v=V[i].v;a+=A8(V[i].p[0]*v);b+=A8(V[i].p[1]*v);V[i].p+=2;V[i].n-=2;}
static void mix(u32*o){volatile Shared*h=SHR;int i;u32 lf=S.lf,ph=S.ph,ph2=S.ph2,inc=h->inc*2,inc2=inc+(inc>>7);static s32 pl_=MID,pr_=MID;s32 lp=S.lp,nl=S.nl,nr=S.nr,rl=S.rl,el=pl_,er=pr_,evol,skid,rough,boost,pl,pr;
  GLIDE(S.evol,h->evol);GLIDE(S.skid,h->skid);GLIDE(S.rough,h->rough);GLIDE(S.boost,h->boost);GLIDE(S.pl,h->passl);GLIDE(S.pr,h->passr);
  evol=S.evol;skid=S.skid*2;rough=S.rough*2;boost=S.boost>>1;pl=S.pl>>2;pr=S.pr>>2;
  if(h->hit!=S.hseq){S.hseq=h->hit;S.hit=255;S.thump=5200;}
  if(h->beep!=S.bseq){S.bseq=h->beep;S.blen=h->beep_len>>1;S.binc=h->beep_inc*2;}
  drums();
  for(i=0;i<N/2;i++){s32 x,n,l,r,m;
    lf=(lf>>1)^((0u-(lf&1))&0xA3000000u);n=((s32)(lf&255)-128)*16;
    /* engine: two detuned saws and a half-speed pulse through a one-pole filter */
    ph+=inc;ph2+=inc2;x=(s32)(ph>>24)+(s32)(ph2>>24)-256+((ph2&0x80000000)?90:-90);
    lp+=(x*16-lp)>>1;m=A8(A4(lp)*evol);
    nl+=(n-nl)>>2;                                   /* mid noise */
    if(skid){S.sph+=0x18000000u+((u32)nl<<18);m+=A8((((s32)S.sph<0)?40:-40)*skid)+A8(A4(nl)*skid);}
    if(rough){rl+=A4(n-rl);m+=A8(rl*rough);}
    if(boost){nr+=(n-nr)>>1;m+=A8(A4(nr)*boost);}
    if(S.hit){s32 a=S.hit;S.tph+=S.thump<<13;m+=A8((nl>>2)*a)+A8((((s32)S.tph<0)?70:-70)*a);if(!(i&15)){if(a>40||(i&16))S.hit=a-1;if(S.thump>1400)S.thump-=48;}}
    if(S.blen>0){S.blen--;S.bph+=S.binc;m+=((s32)S.bph<0)?44:-44;}
    l=r=m+MID;if(pl|pr){l+=A8(nl*pl);r+=A8(nl*pr);}
    if((u32)(l-4)>1026)l=l<4?4:1030;if((u32)(r-4)>1026)r=r<4?4:1030;
    {s32 a=0,b=0,c=0,d=0,x0=(el+l)>>1,y0=(er+r)>>1,x1=l,y1=r;el=l;er=r;
     VOICE(0,a,b)VOICE(1,c,d)VOICE(2,c,d)
     x0+=a+c-(c>>2);y0+=a+c;x1+=b+d-(d>>2);y1+=b+d;                     /* full 22 kHz, cymbals a little right */
     #define LIM(v) if((u32)(v-4)>1026)v=v<4?4:1030;
     LIM(x0)LIM(y0)LIM(x1)LIM(y1)*o++=x0<<16|y0;*o++=x1<<16|y1;}}
  pl_=el;pr_=er;S.lf=lf;S.ph=ph;S.ph2=ph2;S.lp=lp;S.nl=nl;S.nr=nr;S.rl=rl;h->blocks++;}
void audio_irq(void) __attribute__((interrupt_handler));
void audio_irq(void){(void)DMA_CHCR;DMA_CHCR=0;DMA_SAR=(u32)UC(buf[cur]);DMA_TCR=N;DMA_CHCR=0x18E5;cur^=1;mix(buf[cur]);}
void sound_start(void){int i,j;dseen[0]=COMM(4);dseen[1]=COMM(6);for(j=0;j<2;j++)for(i=0;i<N;i++)buf[j][i]=MID<<16|MID;
  PWM_CYCLE=1045;PWM_CTRL=0x0185;for(i=4;i<=MID;i++){for(j=0;(PWM_MONO&0x8000)&&j<4000;j++);PWM_MONO=i;}   /* ramp to the middle: no thump */
  R8(0xFFFFFE72)=0;R32(0xFFFFFFA8)=72;R16(0xFFFFFEE2)=(R16(0xFFFFFEE2)&0xF0FF)|0x0A00;R32(0xFFFFFFB0)=1;
  DMA_CHCR=0;DMA_SAR=(u32)UC(buf[0]);DMA_DAR=0x20004034;DMA_TCR=N;DMA_CHCR=0x18E5;cur=1;
  __asm__ volatile("mov #0x30,r0\n\tldc r0,sr":::"r0");}
