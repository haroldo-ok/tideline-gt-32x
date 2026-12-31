/* course geometry: runs the original Tideline GT course builder (world.c) and writes its cross-sections for bake.cpp */
#include "../gen/world_h.h"
#include <stdint.h>
#define COUNT(a) (int)(sizeof(a)/sizeof*(a))
typedef struct{int32_t x,y,z,cs,sn,k,g,hw,dash,mg;int16_t u[14],h[14];uint8_t mat[16];float lim,whw;}Out;
static FILE*fo;
static int cl(float v){return v>32767?32767:v<-32767?-32767:(int)lrintf(v);}
static void outnode(const Node*n,int i,int base){Out o;memset(&o,0,sizeof o);
  float u[14],h[14];float w=n->hw;
  for(int j=0;j<5;j++){u[4-j]=-(w+.6f+n->l[j].d);h[4-j]=n->l[j].h;u[9+j]=w+.6f+n->r[j].d;h[9+j]=n->r[j].h;}
  u[5]=-(w+.6f);u[6]=-w;u[7]=w;u[8]=w+.6f;h[5]=h[6]=h[7]=h[8]=0;
  if(n->lim<1e8){float L=-n->lim/cosf(n->h-T[M].h);for(int j=0;j<14;j++){if(base==1&&u[j]<L-.15f)u[j]=L-.15f;if(base==0&&u[j]>L+.15f)u[j]=L+.15f;}}   /* the two halves overlap a little: no seam */
  int band=(i%PER)<PER/2;uint8_t*m=o.mat;
  #define DK(hh0,d0,hh1,d1) (fabsf(hh1-hh0)>.9f*fabsf(d1-d0)?16:0)
  for(int j=0;j<5;j++){float d0=j?n->l[j-1].d:0,h0=j?n->l[j-1].h:0;m[4-j]=(band?n->l[j].a:n->l[j].b)|DK(h0,d0,n->l[j].h,n->l[j].d);
    d0=j?n->r[j-1].d:0;h0=j?n->r[j-1].h:0;m[8+j]=(band?n->r[j].a:n->r[j].b)|DK(h0,d0,n->r[j].h,n->r[j].d);}
  m[5]=m[7]=band?CURB:WH;m[6]=RD;
  int mg=0;for(int j=1;j<13;j++)if(j<5||j>8){float t=(u[j]-u[j-1])/(u[j+1]-u[j-1]+1e-6f),e=h[j-1]+(h[j+1]-h[j-1])*t-h[j];
    if(m[j-1]==m[j]&&(fabsf(e)<.03f||fabsf(u[j+1]-u[j-1])<.01f))mg|=1<<j;}
  o.x=lrintf(n->p.x*256);o.y=lrintf(n->p.y*256);o.z=lrintf(n->p.z*256);o.cs=lrintf(cosf(n->h)*16384);o.sn=lrintf(sinf(n->h)*16384);
  for(int j=0;j<14;j++)o.u[j]=cl(u[j]*128),o.h[j]=cl(h[j]*128);o.k=(int)roundf(n->k*4000);o.g=(int)roundf(n->g*1000);o.hw=(int)roundf(n->hw*16);o.dash=(i%PER)==0;o.mg=mg;o.lim=n->lim;o.whw=n->hw;
  fwrite(&o,sizeof o,1,fo);}
int main(void){for(int s=0;s<COUNT(ST);s++){char n[64];sprintf(n,"gen/nodes%d.bin",s);fo=fopen(n,"wb");build(s);int cnt=fork?M+1:TN+1;int hd[4]={M,fork,cnt,BR-8};fwrite(hd,4,4,fo);char nm[32]={0};strcpy(nm,S->name);fwrite(nm,1,32,fo);
    for(int i=0;i<cnt;i++)outnode(&T[i],i,-1);if(fork)for(int b=0;b<2;b++)for(int j=0;j<=BR-8;j++)outnode(&B[b][j],M+j,b);fclose(fo);printf("%d %s M %d fork %d nodes %d\n",s,S->name,M,fork,cnt+(fork?2*(BR-7):0));}return 0;}
