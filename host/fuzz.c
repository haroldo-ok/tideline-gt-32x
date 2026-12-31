/* random pad input for a long time, with sanitizers: every state must survive it and no picture may lose polygons */
#include <stdio.h>
#include <string.h>
#include "../core/game.h"
static u8 fb[SH+1][SW];
int main(void){unsigned s=12345;int i,drop=0,maxp=0,maxd=0,seen=0,legs=0;u16 k=0;long draws=0;game_init();
  for(i=0;i<400000;i++){s=s*1103515245+12345;if((s>>16)%9==0)k=(s>>20)&0xFF;if((s>>16)%50<30)k|=K_B;if(i%3000>400)k&=~(K_START|K_A);if(G.state==S_RACE&&i%7)k&=~K_A;
    if(i%20000<12000&&G.state==S_RACE&&!G.demo&&!G.paused&&!G.count){k=(G.carx>200?K_LEFT:G.carx<-200?K_RIGHT:0)|K_B;if(G.timer<20)G.timer=60;}   /* sometimes drive well, to get far */
    game_tick(k);seen|=1<<G.state;if(G.leg>legs)legs=G.leg;if(i%5)continue;detail=(i/5000)&3;game_view();{int b;for(b=0;b<NBAND;b++){fill_band(&dl,fb[0],SW,b);if(dl.bn[b]>maxd)maxd=dl.bn[b];}}game_hud(&G,fb[0],SW);
    drop+=dl.dropped;if(dl.np>maxp)maxp=dl.np;draws++;for(int x=0;x<SW;x++)if(fb[SH][x]){puts("FAIL drew below the picture");return 1;}}
  printf("%s fuzz: %ld pictures, states %x, legs %d, max polys %d of %d, fullest band %d of %d, dropped %d\n",drop?"FAIL":"ok",draws,seen,legs+1,maxp,MAXPOLY,maxd,BCAP,drop);return drop!=0;}
