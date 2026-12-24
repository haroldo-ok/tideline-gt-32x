/* fixed-point polygon renderer for the SH-2s: far-to-near course strips + sorted meshes, no z-buffer */
#include "render.h"
#define FOC 212
#define CX 160
#define NEAR 640              /* 2.5 m, Q8 */
DList dls[2];DList*volatile dlp=&dls[0];Cam cam;int detail;
#define D (*D_)
/* the current stage's course sits in RAM: cartridge reads are the slowest thing the SH-2 can do */
static Node ncache[MAXNODE];static int cached=-1;
static void load_stage(int s){const Stage*S=&stages[s];int n=S->total+(S->fork?194:0),i;const u32*a=(const u32*)(nodes+S->node);u32*b=(u32*)ncache;for(i=n*(int)sizeof(Node)/4;i;i--)*b++=*a++;cached=s;}
const Node*node_at(int s,int b,int i){const Stage*S=&stages[s];const Node*N=ncache;if(s!=cached)load_stage(s);if(i<0)i=0;
  if(i<S->total&&!(b>=0&&S->fork&&i>=S->total-1))return N+i;
  if(!S->fork)return N+S->total-1;
  i-=S->total-1;if(i>96)i=96;return N+S->total+(b>0?97:0)+i;}
/* ---- polygon list. guard-band clip keeps every coordinate inside 16 bits */
#define GB 1000
static int clipx(s32(*a)[2],int n,s32(*o)[2],int lim,int sg){int k=0,i;for(i=0;i<n;i++){s32*p=a[i],*q=a[i+1==n?0:i+1];int dp=(lim-p[0])*sg,dq=(lim-q[0])*sg;
    if(dp>=0){o[k][0]=p[0];o[k++][1]=p[1];}
    if((dp>=0)!=(dq>=0)){s32 d;if(dq>=0){s32*w=p,v=dp;p=q;q=w;dp=dq;dq=v;}d=dp-dq;o[k][0]=lim;o[k++][1]=p[1]+(s32)((long long)(q[1]-p[1])*dp/d);}}
  return k;}
static void emit2(s32(*s)[2],int n,int col){DList*D_=dlp;int i;s32 t[20][2],u[20][2];s32 lx=1<<30,hx=-(1<<30),ly=lx,hy=hx;Poly*p;
  for(i=0;i<n;i++){if(s[i][0]<lx)lx=s[i][0];if(s[i][0]>hx)hx=s[i][0];if(s[i][1]<ly)ly=s[i][1];if(s[i][1]>hy)hy=s[i][1];}
  if(hx<0||lx>=SW*16||hy<8||ly>=SH*16||((ly+7)>>4)==((hy+7)>>4))return;   /* off screen or between scanlines */
  if(lx<-GB*16||hx>GB*16){n=clipx(s,n,t,-GB*16,-1);n=clipx(t,n,u,GB*16,1);s=u;if(n<3)return;}
  if(ly<-GB*16||hy>GB*16)for(i=0;i<n;i++){if(s[i][1]<-GB*16)s[i][1]=-GB*16;if(s[i][1]>GB*16)s[i][1]=GB*16;}
  if(D.np>=MAXPOLY||D.nxy+n>MAXPT){D.dropped++;return;}
  p=&D.p[D.np];p->pt=D.nxy;p->n=n;p->col=col;p->lo=ly<8?0:(ly+7)>>4;p->hi=hy>=SH*16?SH:(hy+7)>>4;{int b=p->lo>>BSH,e=(p->hi-1)>>BSH;for(;b<=e;b++){int c=D.bn[b];if(c<BCAP){D.bl[b][c]=D.np;D.bn[b]=c+1;}else D.dropped++;}}D.np++;{s16*o=D.xy[D.nxy];D.nxy+=n;for(i=0;i<n;i++){*o++=s[i][0];*o++=s[i][1];}}}
/* the common case, straight from four projected points: no copies unless it needs the guard band */
static void emit4(const s32*a,const s32*b,const s32*c,const s32*d,int col){s32 x0=a[0],y0=a[1],x1=b[0],y1=b[1],x2=c[0],y2=c[1],x3=d[0],y3=d[1],lx,hx,ly,hy;DList*D_;Poly*p;s16*o;int lo,hi,e,np;
  if(y0<y1){ly=y0;hy=y1;}else{ly=y1;hy=y0;}if(y2<ly)ly=y2;if(y2>hy)hy=y2;if(y3<ly)ly=y3;if(y3>hy)hy=y3;
  lo=(s32)(ly+7)>>4;hi=(s32)(hy+7)>>4;if(lo>=hi||hi<=0||lo>=SH)return;
  if(x0<x1){lx=x0;hx=x1;}else{lx=x1;hx=x0;}if(x2<lx)lx=x2;if(x2>hx)hx=x2;if(x3<lx)lx=x3;if(x3>hx)hx=x3;
  if(hx<0||lx>=SW*16)return;
  if(lx<-GB*16||hx>GB*16||ly<-GB*16||hy>GB*16){s32 s[20][2];s[0][0]=x0;s[0][1]=y0;s[1][0]=x1;s[1][1]=y1;s[2][0]=x2;s[2][1]=y2;s[3][0]=x3;s[3][1]=y3;emit2(s,4,col);return;}
  D_=dlp;np=D.np;if(np>=MAXPOLY||D.nxy+4>MAXPT){D.dropped++;return;}
  if(lo<0)lo=0;if(hi>SH)hi=SH;p=&D.p[np];p->pt=D.nxy;p->n=4;p->col=col;p->lo=lo;p->hi=hi;
  o=D.xy[D.nxy];D.nxy+=4;o[0]=x0;o[1]=y0;o[2]=x1;o[3]=y1;o[4]=x2;o[5]=y2;o[6]=x3;o[7]=y3;
  lo>>=BSH;for(e=(hi-1)>>BSH;lo<=e;lo++){int c=D.bn[lo];if(c<BCAP){D.bl[lo][c]=np;D.bn[lo]=c+1;}else D.dropped++;}D.np=np+1;}
static void proj(const V3*v,s32*s){s32 q,x=v->x,y=v->y,h=cam.hor*16;DIVGO((FOC*16)<<16,v->z);q=DIVGET((FOC*16)<<16,v->z);s[0]=CX*16+F16(x,q);s[1]=h-F16(y,q);}
/* cull: skip when the screen winding faces away */
static int away3(const s32*p,const s32*q,const s32*r){s32 a=q[0]-p[0],b=r[1]-p[1],c=r[0]-p[0],d=q[1]-p[1];
  if((u32)(a+30000)<60000&&(u32)(b+30000)<60000&&(u32)(c+30000)<60000&&(u32)(d+30000)<60000)return a*b-c*d<=0;return (long long)a*b-(long long)c*d<=0;}
#define away(s) away3(s[0],s[1],s[2])
static void poly3(const V3*v,int n,int col,int cull){V3 o[12];s32 s[20][2];int i,k=0;
  for(i=0;i<n;i++){const V3*a=&v[i],*b=&v[i+1==n?0:i+1];int ia=a->z>=NEAR,ib=b->z>=NEAR;if(ia)o[k++]=*a;
    if(ia!=ib){s32 t;if(ib){const V3*w=a;a=b;b=w;}  /* same direction for both neighbours of an edge: no cracks */
      t=DIV((NEAR-a->z)<<13,b->z-a->z)<<3;o[k].x=a->x+F16(b->x-a->x,t);o[k].y=a->y+F16(b->y-a->y,t);o[k++].z=NEAR;}}
  if(k<3)return;for(i=0;i<k;i++)proj(&o[i],s[i]);if(cull&&away(s))return;emit2(s,k,col);}
/* ---- course strips */
typedef struct{V3 v[NPT];s32 s[NPT][2];int ok;int band;}XN;
static void xnode(const Node*n,XN*o){s32 dx=n->x-cam.x,dz=n->z-cam.z,bx,bz,rx,rz,y=n->y-cam.y;int j;
  s32 C_=cam.cs<<2,S_=cam.sn<<2;bx=F16(dx,C_)-F16(dz,S_);bz=F16(dx,S_)+F16(dz,C_);
  rx=(n->cs*cam.cs+n->sn*cam.sn)>>12;rz=(n->cs*cam.sn-n->sn*cam.cs)>>12;  /* Q16 */o->ok=1;
  for(j=0;j<NPT;j++){V3*v=&o->v[j];{s32 u=n->u[j]*2;v->x=bx+F16(u,rx);v->z=bz+F16(u,rz);}v->y=y+n->h[j]*2;if(v->z<NEAR)o->ok=0;else proj(v,o->s[j]);}}
static int fogof(int d){return d<24?0:d<48?1:d<78?2:d<112?3:4;}     /* d in nodes */
#define WC(m,f) (32+((f)<<5)+(m))
static void strip4(const XN*a,const XN*b,int i,int j,int col){
  if(a->ok&&b->ok){
    if(a->s[i][0]==a->s[j][0]&&b->s[i][0]==b->s[j][0]&&a->s[i][1]==a->s[j][1]&&b->s[i][1]==b->s[j][1])return;
    emit4(a->s[i],a->s[j],b->s[j],b->s[i],col);}
  else{V3 v[4];if(a->v[i].z<NEAR&&a->v[j].z<NEAR&&b->v[i].z<NEAR&&b->v[j].z<NEAR)return;v[0]=a->v[i];v[1]=a->v[j];v[2]=b->v[j];v[3]=b->v[i];poly3(v,4,col,0);}}
static void lerpv(V3*o,const V3*a,const V3*b,int t){o->x=a->x+(((b->x-a->x)*t)>>8);o->y=a->y+(((b->y-a->y)*t)>>8);o->z=a->z+(((b->z-a->z)*t)>>8);}
/* once one cross-section spans the screen, everything below it is terrain */
static void coverage(const XN*o){int j,m=0;if(!o->ok||o->s[0][0]>0||o->s[NPT-1][0]<SW*16)return;for(j=0;j<NPT;j++)if(o->s[j][1]>m&&!((j<NPT-1&&o->s[j+1][0]<0)||(j&&o->s[j-1][0]>SW*16)))m=o->s[j][1];m=(m+31)>>4;if(m<dl.cover)dl.cover=m;}
static void ribbon(const Node*na,const Node*nb,const XN*a,const XN*b,int step,int f,int d_){int k,j,mg=na->mg&nb->mg;
  /* outer to inner on both sides, skipping flat same-colour joints */
  for(k=0;k<5;k=j){for(j=k+1;j<5&&(mg>>1&1);j++)mg>>=1;mg>>=1;strip4(a,b,k,j,WC(na->mat[k],f));}
  mg=na->mg&nb->mg;for(k=13;k>8;k=j){for(j=k-1;j>8&&(mg&(1<<j));j--);strip4(a,b,j,k,WC(na->mat[k-1],f));}
  if(d_>66){strip4(a,b,5,8,WC(8,f));return;}                                  /* kerbs are under a pixel out there */
  strip4(a,b,6,7,WC(8,f));strip4(a,b,5,6,WC(na->mat[5],f));strip4(a,b,7,8,WC(na->mat[7],f));
  if(na->dash&&f<4&&step==3&&d_<60){V3 q[4],e[2],g[2];  /* two lane lines, 2 of every 6 nodes */
    lerpv(&e[0],&a->v[6],&b->v[6],170);lerpv(&e[1],&a->v[7],&b->v[7],170);g[0]=a->v[6];g[1]=a->v[7];
    for(k=0;k<2;k++){int m=k?171:85,w=3;lerpv(&q[0],&g[0],&g[1],m-w);lerpv(&q[1],&g[0],&g[1],m+w);lerpv(&q[2],&e[0],&e[1],m+w);lerpv(&q[3],&e[0],&e[1],m-w);poly3(q,4,WC(1,f),0);}}}
/* ---- meshes */
static void mesh(int id,s32 wx,s32 wy,s32 wz,s32 cs,s32 sn,int f,int recol,int far_){if(detail>1)far_=1;
  static V3 v[256];static s32 s[256][2];static s16 ord[128];static s32 key[128];const Mesh*m=&meshes[id];const s16(*mv)[3]=mverts+m->v;const Face*F=mfaces+m->f;
  s32 dx=wx-cam.x,dz=wz-cam.z,bx=F16(dx,cam.cs<<2)-F16(dz,cam.sn<<2),bz=F16(dx,cam.sn<<2)+F16(dz,cam.cs<<2),by=wy-cam.y;
  s32 rx=(cs*cam.cs+sn*cam.sn)>>12,rz=(cs*cam.sn-sn*cam.cs)>>12;int i,k,n=0,clip=0;
  if(bz<-6400)return;
  for(i=0;i<m->nv;i++){s32 x=mv[i][0],z=mv[i][2];v[i].x=bx+F16(x,rx)-F16(z,rz);v[i].z=bz+F16(x,rz)+F16(z,rx);v[i].y=by+mv[i][1];if(v[i].z<NEAR)clip=1;else proj(&v[i],s[i]);}
  for(i=0;i<m->nf;i++){if((F[i].flags&2)&&n)continue;if(n>=128)break;
    if(!m->ordered){s32 z=0;int q;for(q=0;q<F[i].n;q++)z+=v[F[i].v[q]].z;z=F[i].n==4?z>>2:DIV(z,F[i].n);for(k=n;k>0&&key[k-1]<z;k--){key[k]=key[k-1];ord[k]=ord[k-1];}key[k]=z;ord[k]=i;n++;}
    else ord[n++]=i;}
  for(k=0;k<n;k++)for(i=ord[k];i<m->nf;i++){const Face*g=&F[i];int q,col;if(i!=ord[k]&&(!(g->flags&2)||far_))break;
    if(g->mat&64){int c=g->mat&15;if(recol){if(c==9)c=recol==1?11:recol==2?8:15;else if(c==11)c=recol==1?5:recol==2?9:2;}col=192+((g->flags>>2)<<4)+c;}
    else col=WC(g->mat|((g->flags&4)<<2),f);
    if(clip){V3 t[8];for(q=0;q<g->n;q++)t[q]=v[g->v[q]];poly3(t,g->n,col,g->flags&1);}
    else if(g->n==4){const s32*A=s[g->v[0]],*B=s[g->v[1]],*C=s[g->v[2]];if((g->flags&1)&&away3(A,B,C))continue;emit4(A,B,C,s[g->v[3]],col);}
    else{s32 t[8][2];for(q=0;q<g->n;q++){t[q][0]=s[g->v[q]][0];t[q][1]=s[g->v[q]][1];}if((g->flags&1)&&away(t))continue;emit2(t,g->n,col);}}}
/* point on the course: idx Q8 nodes, u Q8 metres right of centre */
static void place(int st,int b,int idx,s32 u,s32*x,s32*y,s32*z,s32*cs,s32*sn){const Node*a=node_at(st,b,idx>>8),*q=node_at(st,b,(idx>>8)+1);int f=idx&255;
  *cs=a->cs+(((q->cs-a->cs)*f)>>8);*sn=a->sn+(((q->sn-a->sn)*f)>>8);
  *x=a->x+(((q->x-a->x)*f)>>8)+F16(u,*cs<<2);*y=a->y+(((q->y-a->y)*f)>>8);*z=a->z+(((q->z-a->z)*f)>>8)-F16(u,*sn<<2);}
static void spin(s32*cs,s32*sn,int yaw){s32 c=sintab[(yaw+256)&1023],s=sintab[yaw&1023],a=*cs,b=*sn;*cs=(a*c-b*s)>>14;*sn=(b*c+a*s)>>14;}
static void drawcar(int st,const Car*c,int f){s32 x,y,z,cs,sn;place(st,c->branch,c->idx,c->u,&x,&y,&z,&cs,&sn);spin(&cs,&sn,c->yaw);mesh(c->mesh,x,y+c->hop,z,cs,sn,f,c->recol,0);}
void puff(int st,int b,int idx,s32 u,s32 h,int r,int col){s32 x,y,z,cs,sn;V3 v;s32 s[2],t[8][2];int i;place(st,b,idx,u,&x,&y,&z,&cs,&sn);x-=cam.x;z-=cam.z;
  v.x=F16(x,cam.cs<<2)-F16(z,cam.sn<<2);v.z=F16(x,cam.sn<<2)+F16(z,cam.cs<<2);v.y=y+h-cam.y;if(v.z<NEAR)return;proj(&v,s);r=DIV(r*(FOC*16),v.z);
  for(i=0;i<8;i++){t[i][0]=s[0]+((sintab[(i*128+64)&1023]*r)>>14);t[i][1]=s[1]+((sintab[(i*128+320)&1023]*r)>>14);}emit2(t,8,col);}
static int segs(int st,int b,int from,int to,int cam_i,Car*cars,int nc,int cv){ /* far to near */
  static XN xa,xb;int e=to,k,first=1,step,n;XN*A=&xa,*B=&xb,*T;(void)first;
  xnode(node_at(st,b,e),B);
  while(e>from){int d=e-cam_i;step=d>66-detail*12?6:3;n=((e-1)/step)*step;if(n<from)n=from;d=n-cam_i;
    {const Node*na=node_at(st,b,n);xnode(na,A);if(cv)coverage(A);ribbon(na,node_at(st,b,e),A,B,step,fogof(d),d);}
    {int any=0,j;for(j=0;j<nc;j++){int q=cars[j].idx>>8;if(cars[j].on==1&&q>=n&&q<e&&(b<0||cars[j].branch==b))any=1;}
     for(k=e-1;k>=n;k--){const Node*o=node_at(st,b,k);for(j=0;j<o->on;j++){const Obj*q=&objs[o->ofirst+j];const Node*p=node_at(st,b,k+q->org);mesh(q->mesh,p->x,p->y,p->z,p->cs,p->sn,fogof(k-cam_i),0,d>84);}
      if(any)for(j=0;j<nc;j++)if(cars[j].on==1&&(cars[j].idx>>8)==k&&(b<0||cars[j].branch==b)){Car c=cars[j];if(k-cam_i>34)c.mesh+=2;drawcar(st,&c,0);}}}
    T=A;A=B;B=T;e=n;}
  return e;}
void view_course(int st,int branch,int idx,s32 u,int roll,Car*cars,int nc,Car*hero,int eye){const Stage*S=&stages[st];int t=idx>>8,f=idx&255,i,M=S->total-1,V=150-detail*24;s32 cs=0,sn=0,x,y,z,g=0;s32 h=cam.heading;
  dl.np=dl.nxy=dl.dropped=0;dl.cover=SH;for(i=0;i<NBAND;i++)dl.bn[i]=0;dl.stage=st;
  place(st,branch,idx,u,&x,&y,&z,&cs,&sn);cam.x=x;cam.y=y+eye;cam.z=z;
  /* look along the average of the next eight nodes, sliding smoothly between them */
  cs=sn=0;for(i=0;i<8;i++){const Node*n=node_at(st,branch,t+i);cs+=n->cs;sn+=n->sn;g+=n->g;}
  {const Node*a=node_at(st,branch,t),*q=node_at(st,branch,t+8);cs+=((q->cs-a->cs)*f)>>8;sn+=((q->sn-a->sn)*f)>>8;g=g*256+(q->g-a->g)*f;}
  cam.cs=cs>>3;cam.sn=sn>>3;if(roll)spin(&cam.cs,&cam.sn,roll);
  cam.hor=103+(int)((g*(FOC*3/4))/(8*256*1000));if(eye!=973)cam.hor-=8;dl.hor=cam.hor;
  /* heading in 1/1024 turns, tracked incrementally: no atan needed */
  for(i=0;i<40;i++){s32 e=(cam.sn*sintab[(h+256)&1023]-cam.cs*sintab[h&1023])>>14;if(e>300)h+=e>3000?24:e>700?6:2;else if(e<-300)h-=e<-3000?24:e<-700?6:2;else break;}
  {s32 e=(cam.sn*sintab[(h+256)&1023]-cam.cs*sintab[h&1023])>>14;cam.heading=h&1023;dl.panx=h+(e*10>>10);}   /* sub-step so the skyline glides */
  if(S->fork){ if(t+96>M){int W=V>126?126:V;for(i=0;i<2;i++){int b=branch>=0?!branch^i:i;int to=t+W+12;if(to>M+96)to=M+96;segs(st,b,t>M?t:M,to,t,cars,nc,0);}}
    if(t<M)segs(st,-1,t,t+V<M?t+V:M,t,cars,nc,1);}
  else segs(st,-1,t,t+V<M?t+V:M,t,cars,nc,1);
  if(hero)drawcar(st,hero,0);}
/* ---- fill */
static void span(u8*d,int n,u32 c){while(((unsigned long)d&3)&&n){*d++=c;n--;}{u32*w=(u32*)d;while(n>=16){w[0]=c;w[1]=c;w[2]=c;w[3]=c;w+=4;n-=16;}while(n>=4){*w++=c;n-=4;}d=(u8*)w;}while(n--)*d++=c;}
/* skyline rows are opaque and 324 px wider than a turn, so each row is one shifted longword copy */
static void copyrow(u8*d,const u8*p){u32*o=(u32*)d;const u8*a=p-((unsigned long)p&3);int k=(unsigned long)p&3,i;
#ifdef MARS
  const u32*q=(const u32*)a;u32 x=*q++,y;
  if(!k){o[0]=x;for(i=1;i<SW/4;i++)o[i]=*q++;}
  else if(k==2)for(i=SW/4;i;i--){y=*q++;*o++=x<<16|y>>16;x=y;}
  else if(k==1)for(i=SW/4;i;i--){y=*q++;*o++=x<<8|y>>24;x=y;}
  else for(i=SW/4;i;i--){y=*q++;*o++=x<<24|y>>8;x=y;}
#else
  (void)o;(void)a;(void)k;for(i=0;i<SW;i++)d[i]=p[i];
#endif
}
static void sky(const DList*L,u8*fb,int pitch,int y0,int y1){static const u8 gm[7]={13,11,6,13,6,7,13};int y,hor=L->hor;const u8(*pn)[PANOW]=pano[L->stage];
  for(y=y0;y<y1;y++){u8*d=fb+y*pitch;int r=y-hor+64;
    if(r<0){int c=8;if(r>-48)c+=DIV((r+48)*23,112);if((y&1)&&c<31&&r>-48)c++;span(d,SW,c*0x01010101u);}
    else if(r<64)copyrow(d,pn[r]+((L->panx-160)&1023));
    else if(y<L->cover){int f=fogof(DIV(FOC*20/11,y-hor+1));span(d,SW,WC(gm[L->stage],f)*0x01010101u);}
    else break;}}
#ifdef MARS
extern void fill_rows(u8*row,int n,s32 xa,s32 ma,s32 xb,s32 mb,u32 col);
#endif
/* convex fill: walk both chains down from the top vertex, one span per row */
void fill_band(const DList*L,u8*fb,int pitch,int band){const u16*o=L->bl[band],*oe=o+L->bn[band];int y0=band<<BSH,y1=y0+(1<<BSH);sky(L,fb,pitch,y0,y1);
  for(;o<oe;o++){const Poly*p=&L->p[*o];int lo=p->lo,hi=p->hi;
    {const s16(*q)[2]=(const s16(*)[2])L->xy+p->pt;int n=p->n,k,t=0,y,ia,ib,ea,eb;s32 xa=0,xb=0,ma=0,mb=0;u32 c=p->col*0x01010101u;u8*row;
      for(k=1;k<n;k++)if(q[k][1]<q[t][1])t=k;
      if(lo<y0)lo=y0;if(hi>y1)hi=y1;ia=ib=t;ea=eb=-1;y=lo;row=fb+lo*pitch;
      while(y<hi){int e;
        #define NEXT(i,ed,x,m,step) if(ed<=y){const s16*a,*b;k=n;do{if(!k--)goto done;a=q[i];i step;b=q[i];ed=(b[1]+7)>>4;}while(ed<=y);\
            {s32 dx=(b[0]-a[0])<<16,dy=b[1]-a[1],f,x0;if(dy<=0){dx=0;dy=1;}  /* strip folded over a crest */DIVGO(dx,dy);e=(a[1]+7)>>4;f=(e<<4)+8-a[1];x0=(a[0]<<12)+0x8000;e=y-e;m=DIVGET(dx,dy);x=x0+(m>>4)*f;if(e)x+=m*e;}}  /* always from the edge's own first row, so bands agree */
        NEXT(ia,ea,xa,ma,=ia+1==n?0:ia+1)
        NEXT(ib,eb,xb,mb,=ib?ib-1:n-1)
        e=ea<eb?ea:eb;if(e>hi)e=hi;
#ifdef MARS
        {int m=e-y;fill_rows(row,m,xa,ma,xb,mb,c);row+=m*pitch;y=e;if(y<hi){xa+=ma*m;xb+=mb*m;}}
#else
        for(;y<e;y++,row+=pitch,xa+=ma,xb+=mb){s32 l=xa>>16,r=xb>>16;if(l>r){s32 z=l;l=r;r=z;}if(l<0)l=0;if(r>SW)r=SW;r-=l;
          if(r>0){u8*w=row+l;if(r<8){do *w++=c;while(--r);}
            else{while((unsigned long)w&3){*w++=c;r--;}{u32*v=(u32*)w;for(;r>=16;r-=16,v+=4){v[0]=c;v[1]=c;v[2]=c;v[3]=c;}for(;r>=4;r-=4)*v++=c;w=(u8*)v;}while(r--)*w++=c;}}}
#endif
      }done:;}}}
/* ---- 2D: glyphs are stored as a few rectangles each */
static int gi(char c){if(c>='A'&&c<='Z')return c-'A';if(c>='0'&&c<='9')return 26+c-'0';return c=='!'?37:c=='/'?38:c=='-'?39:36;}
void grect(u8*fb,int p,int x,int y,int w,int h,int col){u32 c=col*0x01010101u;u8*d=fb+y*p+x;if(w<=0)return;
  if(w<8)for(;h>0;h--,d+=p){u8*q=d;int n=w;do *q++=c;while(--n);}
  else for(;h>0;h--,d+=p)span(d,w,c);}
static void glyph(u8*fb,int p,int x,int y,int ch,int sc,int col){const u8*g=glyphrect[ch];int n=*g++;for(;n;n--,g+=2){int a=g[0],b=g[1];
    if(sc==1){int w=b>>4,h=b&15;u8*d=fb+(y+(a&15))*p+x+(a>>4);for(;h;h--,d+=p){u8*q=d;int k=w;do *q++=col;while(--k);}}
    else grect(fb,p,x+(a>>4)*sc,y+(a&15)*sc,(b>>4)*sc,(b&15)*sc,col);}}
void gtext(u8*fb,int p,int x,int y,const char*s,int sc,int col){for(;*s;s++,x+=6*sc){int c=gi(*s);if(c==36)continue;glyph(fb,p,x+sc,y+sc,c,sc,32);glyph(fb,p,x,y,c,sc,col);}}
void gctext(u8*fb,int p,int y,const char*s,int sc,int col){int n=0;while(s[n])n++;gtext(fb,p,160-n*3*sc,y,s,sc,col);}
/* checkerboard darkening. On the 32X this uses the overwrite window, where zero bytes leave the picture alone */
void gdim(u8*fb,int p,int x,int y,int w,int h){int j;x&=~3;w&=~3;for(j=0;j<h;j++){
#ifdef MARS
    u32 c=(j&1)?0x00200020:0x20002000,*d=(u32*)(fb+0x20000+(y+j)*p+x);int n=w>>2;do *d++=c;while(--n);
#else
    int i;for(i=j&1;i<w;i+=2)fb[(y+j)*p+x+i]=32;
#endif
  }}
/* slanted, extruded title lettering */
void glogo(u8*fb,int p,int x,int y,const char*s,int sc,int col,int side){int e;for(;*s;s++,x+=6*sc)for(e=5;e>=0;e--){const u8*g=glyphrect[gi(*s)];int n=*g++;if(e==1||e==2||e==4)continue;
    for(;n;n--,g+=2){int a=g[0],b=g[1],r=a&15,h=b&15,rr;if(b>>4>1)grect(fb,p,x+e+(a>>4)*sc+(6-r)*sc/4,y+e+r*sc,(b>>4)*sc,h*sc,e?side:r<3?col:1);
      else for(rr=r;rr<r+h;rr++)grect(fb,p,x+e+(a>>4)*sc+(6-rr)*sc/4,y+e+rr*sc,(b>>4)*sc,sc,e?side:rr<3?col:1);}}}
void draw_player(int st,const Car*c){drawcar(st,c,0);}
