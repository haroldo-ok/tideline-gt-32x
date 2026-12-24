/* bake: original Tideline GT courses + models -> ROM tables for the real-time 32X renderer (runs on the build host) */
#define poly raster_poly
#define quad raster_quad
#include "raster.h"
#undef poly
#undef quad
#include <stdint.h>
typedef struct{V p[8];int n,m,grp;float bias;int flat;}Cap;
static Cap cap[4096];static int nc,grpn,grpleft;
static void grp(int n){grpn++;grpleft=n;}
static void poly(const V*w,int n,int m0,int m1,float bias){Cap*c=&cap[nc++];(void)m1;if(n>8)n=8;memcpy(c->p,w,n*sizeof(V));c->n=n;c->m=m0;c->bias=bias;c->grp=grpleft>0?grpn:0;if(grpleft>0)grpleft--;}
static void quad(V a,V b,V c,V d,int m0,int m1,float bias){V q[4]={a,b,c,d};poly(q,4,m0,m1,bias);}
/* ---- mesh pool */
#define MV 60000
static int16_t mv[MV][3];static int nmv;static struct{unsigned char n,mat,flags,v[8];}mf[MV];static int nmf;
static struct{int nv,nf,v,f,ordered;float zmin;}ms[4000];static int nms;
static V nrm(const Cap*c){V n=v3(0,0,0);for(int i=0;i<c->n;i++){V a=c->p[i],b=c->p[(i+1)%c->n];n.x+=(a.y-b.y)*(a.z+b.z);n.y+=(a.z-b.z)*(a.x+b.x);n.z+=(a.x-b.x)*(a.y+b.y);}return norm(n);}
/* capture buffer -> deduplicated mesh id; -1 when empty */
static int flush(int ordered,int car){if(!nc)return -1;
  int parent[4096];V N[4096];
  for(int i=0;i<nc;i++){Cap*c=&cap[i];V n=nrm(c);
    if(c->grp){V g=v3(0,0,0);int k=0;for(int j=0;j<nc;j++)if(cap[j].grp==c->grp)for(int q=0;q<cap[j].n;q++)g=add(g,cap[j].p[q]),k++;
      g.x/=k;g.y/=k;g.z/=k;if(dot(n,sub(c->p[0],g))<0){for(int a=0,b=c->n-1;a<b;a++,b--){V t=c->p[a];c->p[a]=c->p[b];c->p[b]=t;}n=v3(-n.x,-n.y,-n.z);}}
    else if(car&&fabsf(n.z)>.9f&&n.z>0){for(int a=0,b=c->n-1;a<b;a++,b--){V t=c->p[a];c->p[a]=c->p[b];c->p[b]=t;}n=v3(-n.x,-n.y,-n.z);}
    N[i]=n;}
  for(int i=0;i<nc;i++){parent[i]=-1;if(ordered||cap[i].bias<=1)continue;float best=1.5f;
    for(int j=0;j<nc;j++)if(cap[j].bias<=1){float d=0;for(int q=0;q<cap[i].n;q++)d=fmaxf(d,fabsf(dot(N[j],sub(cap[i].p[q],cap[j].p[0]))));if(d<best)best=d,parent[i]=j;}}
  int V0=nmv,F0=nmf;float zm=1e9;
  int ord[4096],no=0;for(int i=0;i<nc;i++)if(parent[i]<0){ord[no++]=i;for(int j=0;j<nc;j++)if(parent[j]==i)ord[no++]=j;}
  for(int k=0;k<no;k++){Cap*c=&cap[ord[k]];int fl=0;V n=N[ord[k]];
    if(c->grp||(car&&n.z<-.9f))fl|=1; if(parent[ord[k]]>=0)fl|=2;
    float s=n.y*.8f-n.x*.45f-n.z*.30f;if(!c->grp&&!car)s=1;int sh;
    if(car){sh=s>.72f?0:s>.28f?1:s>-.1f?2:3;if(!c->grp)sh=1;fl|=sh<<2;}else fl|=(s<.12f)<<2;
    mf[nmf].n=c->n;mf[nmf].mat=c->m&15|(car?64:0);
    for(int q=0;q<c->n;q++){int16_t v[3]={lrintf(c->p[q].x*256),lrintf(c->p[q].y*256),lrintf(c->p[q].z*256)};if(c->p[q].z<zm)zm=c->p[q].z;
      int j;for(j=V0;j<nmv;j++)if(!memcmp(mv[j],v,6))break;if(j==nmv)memcpy(mv[nmv++],v,6);if(j-V0>255){fprintf(stderr,"mesh too big\n");exit(1);}mf[nmf].v[q]=j-V0;}
    for(int q=c->n;q<8;q++)mf[nmf].v[q]=0;
    mf[nmf++].flags=fl;}
  int nv=nmv-V0,nf=nmf-F0;nc=0;
  if(!car)for(int i=0;i<nms;i++)if(ms[i].nv==nv&&ms[i].nf==nf&&ms[i].ordered==ordered&&!memcmp(mv+ms[i].v,mv+V0,nv*6)&&!memcmp(mf+ms[i].f,mf+F0,nf*sizeof mf[0])){nmv=V0;nmf=F0;return i;}
  ms[nms].nv=nv;ms[nms].nf=nf;ms[nms].v=V0;ms[nms].f=F0;ms[nms].ordered=ordered;ms[nms].zmin=zm;return nms++;}
/* car shapes take material l; the renderer shades them */
static float B0;static void f4(V a,V b,V c,V d,int l,int k){(void)k;V q[4]={a,b,c,d};poly(q,4,l,l,1);}
#include "../gen/cars_cap.h"
/* ---- objects */
#define MAXNODE 1088
static struct{int at,org,mesh;}ob[20000];static int nob;static int curI;
static void emit(int i,int ordered){int m=flush(ordered,0);if(m<0)return;int o=(int)floorf(ms[m].zmin/2.2f);if(o<-3)o=-1;if(o>0)o=0;ob[nob].at=i+o<0?0:i+o;ob[nob].org=i;ob[nob++].mesh=m;}
#include "../gen/world_cap.h"
static void obj(int t,const Node*n,int side,int idx){Node f=*n;f.p=v3(0,0,0);f.h=0;obj_(t,&f,side,idx);emit(curI,0);}
static void chev(const Node*n,int side,int dir){Node f=*n;f.p=v3(0,0,0);f.h=0;chev_(&f,side,dir);emit(curI,0);}
/* capture made in world space -> node space */
static void tolocal(const Node*n){float c=cosf(n->h),s=sinf(n->h);for(int i=0;i<nc;i++)for(int q=0;q<cap[i].n;q++){V a=sub(cap[i].p[q],n->p);cap[i].p[q]=v3(a.x*c-a.z*s,a.y,a.x*s+a.z*c);}}
/* ---- output */
static FILE*fo;static int nnode,nobj;static FILE*fobj;
static int cl(float v){return v>32767?32767:v<-32767?-32767:(int)lrintf(v);}
static void outnode(const Node*n,int i,int base){
  float u[14],h[14];float w=n->hw;
  for(int j=0;j<5;j++){u[4-j]=-(w+.6f+n->l[j].d);h[4-j]=n->l[j].h;u[9+j]=w+.6f+n->r[j].d;h[9+j]=n->r[j].h;}
  u[5]=-(w+.6f);u[6]=-w;u[7]=w;u[8]=w+.6f;h[5]=h[6]=h[7]=h[8]=0;
  if(n->lim<1e8)for(int j=0;j<14;j++){if(base==1&&u[j]<-n->lim)u[j]=-n->lim;if(base==0&&u[j]>-n->lim)u[j]=-n->lim;}
  int band=(i%PER)<PER/2;unsigned char m[13];
  #define DK(hh0,d0,hh1,d1) (fabsf(hh1-hh0)>.9f*fabsf(d1-d0)?16:0)
  for(int j=0;j<5;j++){float d0=j?n->l[j-1].d:0,h0=j?n->l[j-1].h:0;m[4-j]=(band?n->l[j].a:n->l[j].b)|DK(h0,d0,n->l[j].h,n->l[j].d);
    d0=j?n->r[j-1].d:0;h0=j?n->r[j-1].h:0;m[8+j]=(band?n->r[j].a:n->r[j].b)|DK(h0,d0,n->r[j].h,n->r[j].d);}
  m[5]=m[7]=band?CURB:WH;m[6]=RD;
  int mg=0;for(int j=1;j<13;j++)if(j<5||j>8){float t=(u[j]-u[j-1])/(u[j+1]-u[j-1]+1e-6f),e=h[j-1]+(h[j+1]-h[j-1])*t-h[j];
    if(m[j-1]==m[j]&&(fabsf(e)<.03f||fabsf(u[j+1]-u[j-1])<.01f))mg|=1<<j;}
  int of=nobj,on=0;for(int j=0;j<nob;j++)if(ob[j].at==i){fprintf(fobj,"{%d,%d},",ob[j].org-i,ob[j].mesh);nobj++;on++;}
  fprintf(fo,"{%ld,%ld,%ld,%ld,%ld,{",lrintf(n->p.x*256),lrintf(n->p.y*256),lrintf(n->p.z*256),lrintf(cosf(n->h)*16384),lrintf(sinf(n->h)*16384));
  for(int j=0;j<14;j++)fprintf(fo,"%d,",cl(u[j]*128));fprintf(fo,"},{");for(int j=0;j<14;j++)fprintf(fo,"%d,",cl(h[j]*128));fprintf(fo,"},{");
  for(int j=0;j<13;j++)fprintf(fo,"%d,",m[j]);
  fprintf(fo,"},%d,%d,%d,%d,%d,%d,%d},\n",(int)roundf(n->k*4000),(int)roundf(n->g*1000),(int)roundf(n->hw*16),of,on,(i%PER)==0,mg);nnode++;}
/* ---- panorama: 1024 x 64, 0 = see the sky */
static unsigned char pn[64][1024];
#define WC(m,fog,dk) (32+(fog)*32+(m)+(dk)*16)
static void ptri(float x0,float y0,float x1,float y1,float x2,float y2,int c){float X[3]={x0,x1,x2},Y[3]={y0,y1,y2};
  for(int y=0;y<64;y++){float p=y+.5f,l=1e9,r=-1e9;for(int e=0;e<3;e++){int f=(e+1)%3;if((Y[e]<=p)!=(Y[f]<=p)){float x=X[e]+(p-Y[e])/(Y[f]-Y[e])*(X[f]-X[e]);l=fminf(l,x);r=fmaxf(r,x);}}
    for(int x=(int)ceilf(l-.5f);x<=(int)floorf(r-.5f);x++)pn[63-y][x&1023]=c;}}
static void panorama(int th){memset(pn,0,sizeof pn);TH=th;
  if(th==5||th==6)for(int i=0;i<260;i++){unsigned h=hsh(i*7919+th);pn[(h>>12)%58][h&1023]=WC(WH,(h>>20)%5,(h>>25)&1);}
  if(th==5)for(int x=0;x<1024;x++){float a=x*6.2832f/1024;float b=26+9*sinf(a*3)+5*sinf(a*7+1),t=14+8*sinf(a*11)+4*sinf(a*31);
    for(int y=0;y<(int)t;y++){int r=63-(int)(b+y);if(r<0||r>63)continue;float f=y/t;int s=f<.15f?1:f<.4f?0:f<.7f?2:3;static const int by[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};if(by[r&3][x&3]<15-f*13)pn[r][x]=4+s;}}
  if(th!=2&&th!=1){float r=th==5?9:th==6?12:17,cx=300,cy=th==5?50:th==3?22:38;for(int y=0;y<64;y++)for(int x=0;x<1024;x++){float d=hypotf(x-cx,63-y-cy);if(d<r){int bar=th==6&&((63-y)<cy)&&((63-y)&3)==0;if(!bar)pn[y][x]=WC(th==6?A0:th==3?CURB:WH,th==5?0:d>r-2?1:0,0);}}}
  for(int layer=0;layer<2;layer++){int n=layer?16:11,f=layer?2:4;
   for(int i=0;i<n;i++){unsigned h=hsh(i*31+th*977+5+layer*3333);float w=1024.f/n,x=i*w+(h>>18)%20;float ht,sc=layer?1:1.45f;
    switch(th){
    case 0:case 3:ht=(7+h%12)*sc;if(!(h&0x300))break;for(int q=0;q<3;q++){float a=x+w*q*.32f,e=ht*(.55f+((h>>(q*4))&7)/14.f);ptri(a-w*.32f,0,a,e,a+4,0,WC(FARL,f,0));ptri(a,e,a+4,0,a+w*.36f,0,WC(FARD,f,0));}break;
    case 4:ht=(14+h%18)*sc;if(ht>50)ht=50;{float a=x+4,b=x+w-8,c=a+8,d=b-8;
      ptri(a,0,c,ht,d,ht,WC(FARL,f,0));ptri(a,0,d,ht,b,0,WC(FARL,f,0));ptri(d-12,0,d-6,ht,d,ht,WC(FARD,f,0));ptri(d-12,0,d,ht,b,0,WC(FARD,f,0));
      for(int q=1;q<4;q++){float y=ht*q/4;ptri(a+8*q/4.f,y,d-9,y+1.6f,d-9,y,WC(FARL,f-1,1));}break;}
    case 6:for(int q=0;q<5;q++){unsigned g=hsh(h+q*77);float a=i*w+q*w/5,b=a+w/5-2;ht=(7+g%26)*sc;ptri(a,0,a,ht,b,ht,WC(FARD,f,0));ptri(a,0,b,ht,b,0,WC(FARD,f,0));
        for(int y=2;y<ht-2;y+=3)for(int X=a+2;X<b-2;X+=3)if(hsh(X*131+y*17+i)%5<2)pn[63-y][X&1023]=pn[62-y][X&1023]=WC((g&64)?CURB:A0,layer?1:3,0);}break;
    default:ht=(17+h%20)*sc;if(ht>54)ht=54;{float m=x+w*(.35f+(h>>8)%30/100.f),l=x-w*.4f,r=x+w*1.4f;
      ptri(l,0,m,ht,m-6,0,WC(FARL,f,0));ptri(m-6,0,m,ht,r,0,WC(FARD,f,0));ptri(m-6,0,m,ht,m+(r-m)*.3f,0,WC(FARD,f-1>0?f-1:0,1));
      if(th==5||th==1){float s=.3f;ptri(m-s*(m-l),ht*(1-s),m,ht,m-2,ht*(1-s*1.3f),WC(WH,f,0));ptri(m-2,ht*(1-s*1.3f),m,ht,m+s*(r-m)*.8f,ht*(1-s*.8f),WC(G1,f,0));}}
    }}}}
int main(int c,char**v){(void)c;FILE*pf=fopen("gen/pal_in.txt","r");(void)v;static int P[8][16][3];for(int s=0;s<8;s++)for(int i=0;i<16;i++)for(int k=0;k<3;k++)if(fscanf(pf,"%d",&P[s][i][k])!=1)return 1;
  fo=fopen("gen/course.c","w");fobj=fopen("gen/objs.inc","w");fprintf(fo,"#include \"../core/types.h\"\nconst Node nodes[]={\n");
  cy_=1;sy_=0;roll=0;yOff=0;B0=1;
  hero(0);flush(1,1);hero(1);flush(1,1);hatch();flush(1,1);van();flush(1,1);
  shadow(.98f,-1.7f,1.7f);blk(.88f,-1.65f,1.7f,.1f,.9f,-1.7f,1.7f,.9f,9,10);blk(.86f,-1.68f,.8f,.9f,.68f,-1.4f,.2f,1.55f,7,7);pan(-.86f,.86f,.62f,.85f,-1.72f,8);flush(1,1);
  shadow(1.08f,-2.2f,2.2f);blk(1,-2.2f,2.2f,.1f,1,-2.2f,2.2f,1.0f,11,12);blk(1,-2.2f,2.2f,1.0f,.9f,-2.1f,1.5f,1.5f,15,4);pan(-.95f,.95f,.62f,.9f,-2.23f,8);flush(1,1);
  static char st[4000];char*q=st;
  for(int s=0;s<7;s++){build(s);nob=0;int nb=nnode;int ob0=nobj;(void)ob0;
    int end=fork?M:TN;
    for(curI=0;curI<end;curI++){scenery(&T[curI],curI,&S->s[T[curI].sec],0);Node f=T[curI];f.p=v3(0,0,0);f.h=0;
      if(S->start&&curI==14){gantry(&f,0);emit(curI,0);}if(!fork&&curI==M-60){gantry(&f,1);emit(curI,0);}}
    int cnt=fork?M+1:TN+1;
    for(int i=0;i<cnt;i++)outnode(&T[i],i,-1);
    if(fork)for(int b=0;b<2;b++){nob=0;for(int j=0;j<=BR-8;j++){curI=M+j;Node*n=&B[b][j];if(j>12&&j<BR-8)scenery(n,curI,&S->s[T[M].sec],b?-1:1);
        if(!b&&j==34){Node d=T[M];O=v3(0,0,0);OC=1;OS=0;(void)d;for(int i=0;i<2;i++){float o=i?1.3f:-1.3f;int e=i?1:-1;box(o-1.2f,o+1.2f,1,3.2f,0,.2f,A0,A0,A0);box(o-.1f,o+.1f,0,1,.1f,.2f,FARD,FARD,FARD);OB=1.02f;V t[3]={L(o-e*.7f,1.3f,-.05f),L(o-e*.7f,2.9f,-.05f),L(o+e*.8f,2.1f,-.05f)};poly(t,3,WH,WH,OB);OB=1;}
          for(int i=0;i<nc;i++)for(int z=0;z<cap[i].n;z++){V*p=&cap[i].p[z];float cc=cosf(T[M].h),ss=sinf(T[M].h);float X=p->x,Z=p->z+STEP*34;*p=v3(T[M].p.x+X*cc+Z*ss,T[M].p.y+p->y,T[M].p.z-X*ss+Z*cc);}
          tolocal(n);emit(curI,0);}
        if(j==BR-8){portal(n,b?1:-1);Cap k=cap[nc-1];memmove(cap+1,cap,(nc-1)*sizeof(Cap));cap[0]=k;tolocal(n);emit(curI,1);ob[nob-1].at=curI;}}
      for(int j=0;j<=BR-8;j++)outnode(&B[b][j],M+j,b);}
    if(nnode-nb>MAXNODE){fprintf(stderr,"stage %d: %d nodes, raise MAXNODE\n",s,nnode-nb);return 1;}
    q+=sprintf(q,"{%d,%d,%d,%d,%d,%d,\"%s\"},\n",fork?M:M-20,fork,fork?BR-9:0,cnt,nb,0,S->name);}
  fprintf(fo,"};\nconst Stage stages[7]={\n%s};\n",st);fclose(fobj);
  fprintf(fo,"const Obj objs[]={\n");{FILE*f=fopen("gen/objs.inc","r");int ch;while((ch=fgetc(f))!=EOF)fputc(ch,fo);fclose(f);}fprintf(fo,"};\nconst Mesh meshes[]={\n");
  for(int i=0;i<nms;i++)fprintf(fo,"{%d,%d,%d,%d,%d},\n",ms[i].nv,ms[i].nf,ms[i].v,ms[i].f,ms[i].ordered);
  fprintf(fo,"};\nconst s16 mverts[][3]={\n");for(int i=0;i<nmv;i++)fprintf(fo,"{%d,%d,%d},\n",mv[i][0],mv[i][1],mv[i][2]);
  fprintf(fo,"};\nconst Face mfaces[]={\n");for(int i=0;i<nmf;i++){fprintf(fo,"{%d,%d,%d,{",mf[i].n,mf[i].mat,mf[i].flags);for(int k=0;k<8;k++)fprintf(fo,"%d,",mf[i].v[k]);fprintf(fo,"}},\n");}
  fprintf(fo,"};\nconst s16 sintab[1024]={");for(int i=0;i<1024;i++)fprintf(fo,"%ld,",lrintf(16384*sinf(i*6.2831853f/1024)));fprintf(fo,"};\n");
  /* palettes */
  fprintf(fo,"const u8 stage_pal[7][256][3]={\n");
  for(int s=0;s<7;s++){static float p[256][3];memset(p,0,sizeof p);float base[16][3];
    static const float lv[4]={14,96,176,250};for(int i=0;i<16;i++)for(int k=0;k<3;k++){float g=(lv[P[s][i][0]]+lv[P[s][i][1]]*2+lv[P[s][i][2]])/4;base[i][k]=lv[P[s][i][k]]*.88f+g*.12f;}
    if(s!=6)for(int k=0;k<3;k++)base[RD][k]=base[RD][k]*.92f;
    if(s==6)for(int k=0;k<3;k++)base[FARD][k]=(float[]){22,18,44}[k],base[WA][k]=(float[]){20,24,120}[k];
    float*sk0=base[SK0],*sk1=base[SK1];
    static const float hud[8][3]={{0,0,0},{250,250,250},{255,214,60},{240,60,40},{120,250,190},{190,255,220},{60,190,170},{60,90,170}};
    memcpy(p,hud,sizeof hud);
    for(int i=0;i<24;i++)for(int k=0;k<3;k++){float t=i/23.f;t=t*t*(3-2*t);p[8+i][k]=sk0[k]*(1-t)*(.75f+.25f*t)+sk1[k]*t;}
    for(int f=0;f<5;f++)for(int d=0;d<2;d++)for(int m=0;m<16;m++)for(int k=0;k<3;k++){static const float fg[5]={0,.16f,.34f,.52f,.7f};float x=base[m][k]*(d?.66f:1);p[32+f*32+d*16+m][k]=x*(1-fg[f])+sk1[k]*.92f*fg[f];}
    for(int sh=0;sh<4;sh++)for(int m=0;m<16;m++)for(int k=0;k<3;k++){static const float g[4]={1.12f,1,.74f,.52f};float x=lv[P[7][m][k]]*g[sh];if(m==14)x=lv[P[s][RD][k]]*.4f;if(m==8||m==13)x=lv[P[7][m][k]];p[192+sh*16+m][k]=x;}
    fprintf(fo,"{");for(int i=0;i<256;i++){for(int k=0;k<3;k++){int x=p[i][k];fprintf(fo,"%s%d%s",k?"":"{",x<0?0:x>255?255:x,k<2?",":"},");}}fprintf(fo,"},\n");}
  fprintf(fo,"};\nconst u8 pano[7][64][PANOW]={\n");for(int s=0;s<7;s++){panorama(s);fprintf(fo,"{");for(int y=0;y<64;y++){fprintf(fo,"{");{int c=8+(y+48)*23/112,fr=(y+48)*23%112;if((y&1)&&fr>40&&c<31)c++;for(int x=0;x<1348;x++){int p=pn[y][x&1023];fprintf(fo,"%d,",p?p:c);}}fprintf(fo,"},");}fprintf(fo,"},\n");}
  fprintf(fo,"};\n");fclose(fo);
  fprintf(stderr,"nodes %d objects %d meshes %d verts %d faces %d  rom ~%d KB\n",nnode,nobj,nms,nmv,nmf,(nnode*96+nobj*4+nms*16+nmv*6+nmf*11+7*64*1348)/1024);return 0;}
