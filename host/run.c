/* headless desktop shell: runs the exact core with a script and writes screenshots.  run <script> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../core/game.h"
static u8 fb[SH][SW],fb2[SH][SW];static int maxp,maxv,bad,badb,drop;static long polys,frames;
static void draw(void){int c;game_view();memset(fb,0,sizeof fb);{int b;for(b=NBAND-1;b>=0;b--)fill_band(&dl,fb[0],SW,b);memset(fb2,0,sizeof fb2);for(b=0;b<NBAND;b++)fill_band(&dl,fb2[0],SW,b);}
 if(memcmp(fb,fb2,sizeof fb))badb++; /* band split must be invisible */
  for(c=0;c<SW*SH;c++)if(!((u8*)fb)[c]){if(getenv("WHERE"))fprintf(stderr,"hole %d,%d stage %d clip %d pos %d hor %d cover %d\n",c%SW,c/SW,G.stage,G.clip,G.pos,dl.hor,dl.cover);bad++;}
  if(dl.np>maxp)maxp=dl.np;if(dl.nxy>maxv)maxv=dl.nxy;drop+=dl.dropped;polys+=dl.np;frames++;game_hud(&G,fb[0],SW);}
static void shot(const char*n){FILE*f=fopen(n,"wb");const u8*p;int i,k;draw();p=game_palette(dl.theme);fprintf(f,"P6 %d %d 255\n",SW,SH);for(i=0;i<SW*SH;i++)for(k=0;k<3;k++){int q=((u8*)fb)[i],v=(q>=192&&(q&15)==10?car_paint(G.car)[((q-192)>>4)*3+k]:p[q*3+k])>>3;fputc(v<<3|v>>2,f);}fclose(f);}
static int var(const char*n){
#define X(v) if(!strcmp(n,#v))return G.v;
  X(state)X(leg)X(stage)X(clip)X(timer)X(finished)X(pos)X(carx)X(speed)X(score)X(hits)X(overs)X(close_calls)X(total_t)X(drift)X(track)X(paused)X(demo)X(cur)X(mode)X(level)X(course)X(car)X(gm)X(gl)X(cars)X(combo)X(best_combo)X(rgap)X(rwin)X(newbest)X(ticks)
  if(!strncmp(n,"ta",2))return ta[n[2]-'0'];if(!strcmp(n,"hi_new"))return hi_new;fprintf(stderr,"var %s\n",n);exit(2);}
static u16 keysof(const char*s){u16 k=0;if(strstr(s,"left"))k|=K_LEFT;if(strstr(s,"right"))k|=K_RIGHT;if(strstr(s,"up"))k|=K_UP;if(strstr(s,"down"))k|=K_DOWN;if(strstr(s,"btna"))k|=K_A;if(strstr(s,"gas"))k|=K_B;if(strstr(s,"brake"))k|=K_A;if(strstr(s,"start"))k|=K_START;return k;}
int main(int c,char**v){char l[200],a[80],b[80],o[8];u16 k=0;int n,line=0,fail=0,every=0;FILE*f=fopen(v[1],"r");(void)c;game_init();
  #define T1 {game_tick(k);if(every&&G.ticks%every==0)draw();}
  while(fgets(l,200,f)){line++;if(sscanf(l,"run %d",&n)==1)while(n--)T1
    else if(sscanf(l,"shot %79s",a)==1)shot(a);
    else if(sscanf(l,"hold %79s",a)==1)k=keysof(a);
    else if(sscanf(l,"tap %79s",a)==1){u16 q=k;k|=keysof(a);T1 T1 k=q;T1}
    else if(sscanf(l,"every %d",&n)==1)every=n;
    else if(sscanf(l,"detail %d",&n)==1)detail=n;
    else if(sscanf(l,"route %d",&n)==1)G.demo_route=n;
    else if(sscanf(l,"demo %d",&n)==1)G.demo=n;
    else if(sscanf(l,"print %79s",a)==1)printf("%s=%d ",a,var(a));
    else if(sscanf(l,"until %79s %7s %79s %d",a,o,b,&n)==4){while(n>0){int x=var(a),y=atoi(b);if(o[0]=='='?x==y:o[0]=='>'?x>y:x<y)break;T1 n--;}if(n<=0){printf("FAIL line %d: %s",line,l);fail++;}}
    else if(sscanf(l,"expect %79s %7s %79s",a,o,b)==3){int x=var(a),y=atoi(b);if(!(o[0]=='='?x==y:o[0]=='>'?x>y:x<y)){printf("FAIL line %d (%d): %s",line,x,l);fail++;}}}
  {u8 s[SAVESZ];Hi q[8];u16 t[8],t2;save_export(s);memcpy(q,hi,sizeof hi);memcpy(t,ta,sizeof ta);memset(hi,0,sizeof hi);memset(ta,0,sizeof ta);if(!save_import(s)||memcmp(q,hi,sizeof hi)||memcmp(t,ta,sizeof ta)){puts("FAIL save round trip");fail++;}
   t2=ta[0];s[20]^=1;if(save_import(s)||hi[0].score!=6500||ta[0]!=t2){puts("FAIL corrupt records");fail++;}s[20]^=1;s[80]^=1;if(save_import(s)||memcmp(q,hi,sizeof hi)||ta[0]!=0xFFFF){puts("FAIL corrupt times");fail++;}}
  printf("\n%s %s: frames %ld avg polys %ld max polys %d pts %d dropped %d holes %d band-mismatch %d\n",fail||bad>frames/4||badb||drop?"FAIL":"ok",v[1],frames,frames?polys/frames:0,maxp,maxv,drop,bad,badb);return fail||bad>frames/4||badb||drop;}
