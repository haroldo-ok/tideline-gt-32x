/* fixed-point polygon renderer for the SH-2s: far-to-near course strips + sorted meshes, no z-buffer */
#include "render.h"
#define FOC 212
#define CX 160
#define NEAR 640              /* 2.5 m, Q8 */
DList dls[2];DList*volatile dlp=&dls[0];Cam cam;int detail;
#define D (*D_)
/* the current stage's course sits in RAM: cartridge reads are the slowest thing the SH-2 can do */
static Node ncache[MAXNODE];static int cached=-1;
/* colour tables of the current theme: [fog][material] -> palette entry */
static u8 mt[5][192] __attribute__((aligned(4)));static int mt_th=-1;
static void load_theme(int t){int i;const u32*a=(const u32*)lut[t][0];u32*b=(u32*)mt[0];if(t==mt_th)return;for(i=0;i<240;i++)*b++=*a++;mt_th=t;}
int ground_col(int m,int f){return mt[f][m];}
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
  p=&D.p[D.np];p->pt=D.nxy;p->n=n;p->col=col;{int t=0;for(i=1;i<n;i++)if(s[i][1]<s[t][1])t=i;p->top=t;}p->lo=ly<8?0:(ly+7)>>4;p->hi=hy>=SH*16?SH:(hy+7)>>4;{int b=p->lo>>BSH,e=(p->hi-1)>>BSH;for(;b<=e;b++){int c=D.bn[b];if(c<BCAP){D.bl[b][c]=D.np;D.bn[b]=c+1;}else D.dropped++;}}D.np++;{s16*o=D.xy[D.nxy];D.nxy+=n;for(i=0;i<n;i++){*o++=s[i][0];*o++=s[i][1];}}}
/* the common case, straight from four projected points: no copies unless it needs the guard band */
static void emit4(const s32*a,const s32*b,const s32*c,const s32*d,int col){s32 x0=a[0],y0=a[1],x1=b[0],y1=b[1],x2=c[0],y2=c[1],x3=d[0],y3=d[1],lx,hx,ly,hy;DList*D_;Poly*p;s16*o;int lo,hi,e,np;
  if(y0<y1){ly=y0;hy=y1;}else{ly=y1;hy=y0;}if(y2<ly)ly=y2;if(y2>hy)hy=y2;if(y3<ly)ly=y3;if(y3>hy)hy=y3;
  lo=(s32)(ly+7)>>4;hi=(s32)(hy+7)>>4;if(lo>=hi||hi<=0||lo>=SH)return;
  if(x0<x1){lx=x0;hx=x1;}else{lx=x1;hx=x0;}if(x2<lx)lx=x2;if(x2>hx)hx=x2;if(x3<lx)lx=x3;if(x3>hx)hx=x3;
  if(hx<0||lx>=SW*16)return;
  if(lx<-GB*16||hx>GB*16||ly<-GB*16||hy>GB*16){s32 s[20][2];s[0][0]=x0;s[0][1]=y0;s[1][0]=x1;s[1][1]=y1;s[2][0]=x2;s[2][1]=y2;s[3][0]=x3;s[3][1]=y3;emit2(s,4,col);return;}
  D_=dlp;np=D.np;if(np>=MAXPOLY||D.nxy+4>MAXPT){D.dropped++;return;}
  if(lo<0)lo=0;if(hi>SH)hi=SH;p=&D.p[np];p->pt=D.nxy;p->n=4;p->top=ly==y0?0:ly==y1?1:ly==y2?2:3;p->col=col;p->lo=lo;p->hi=hi;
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
  {const s32 hor=cam.hor*16;
  for(j=0;j<NPT;j++){V3*v=&o->v[j];s32 u=n->u[j]*2,Z=bz+F16(u,rz),X,Y;v->z=Z;
    if(Z<NEAR){o->ok=0;v->x=bx+F16(u,rx);v->y=y+n->h[j]*2;}
    else{s32 r,*e=o->s[j];DIVGO((FOC*16)<<16,Z);v->x=X=bx+F16(u,rx);v->y=Y=y+n->h[j]*2;r=DIVGET((FOC*16)<<16,Z);e[0]=CX*16+F16(X,r);e[1]=hor-F16(Y,r);}}}}
static int fogof(int d){return d<24?0:d<48?1:d<78?2:d<112?3:4;}     /* d in nodes */
#define WC(m,f) mt[f][m]
static void strip4(const XN*a,const XN*b,int i,int j,int col){
  if(a->ok&&b->ok){
    if(a->s[i][0]==a->s[j][0]&&b->s[i][0]==b->s[j][0]&&a->s[i][1]==a->s[j][1]&&b->s[i][1]==b->s[j][1])return;
    emit4(a->s[i],a->s[j],b->s[j],b->s[i],col);}
  else{V3 v[4];if(a->v[i].z<NEAR&&a->v[j].z<NEAR&&b->v[i].z<NEAR&&b->v[j].z<NEAR)return;v[0]=a->v[i];v[1]=a->v[j];v[2]=b->v[j];v[3]=b->v[i];poly3(v,4,col,0);}}
static void lerpv(V3*o,const V3*a,const V3*b,int t){o->x=a->x+(((b->x-a->x)*t)>>8);o->y=a->y+(((b->y-a->y)*t)>>8);o->z=a->z+(((b->z-a->z)*t)>>8);}
/* once one cross-section spans the screen, everything below it is terrain */
static void coverage(const XN*o){int j,m=0;if(!o->ok||o->s[0][0]>0||o->s[NPT-1][0]<SW*16)return;for(j=0;j<NPT;j++)if(o->s[j][1]>m&&!((j<NPT-1&&o->s[j+1][0]<0)||(j&&o->s[j-1][0]>SW*16)))m=o->s[j][1];m=(m+111)>>4;if(m<dl.cover)dl.cover=m;}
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
static const u8 paint[6][16]={{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},{0,1,2,4,4,5,6,7,8,9,10,11,12,13,14,15},{0,1,2,3,4,5,6,7,3,8,10,11,12,13,14,15},{0,1,2,3,4,5,6,7,9,3,10,11,12,13,14,15},{0,1,2,3,4,5,6,7,11,5,10,11,12,13,14,15},{0,1,2,3,4,5,6,7,15,1,10,11,12,13,14,15}};
/* the painting order for this side of the model and this distance was worked out at build time: no sorting, no hidden faces */
#define MAXMV 448
int hor_bias;int mesh_half;   /* mesh_half: toy-sized cars on the route map */
/* model space -> screen. m: Q14 rows for z, x, y; the vertex, once done, stays in v[] for the other faces that share it */
typedef struct{s32 x,y,z,sx,sy;}PV;
typedef struct{s16 m[10];s32 tz,tx,ty,hor,cx,dvd,near;const s16(*mv)[3];PV*v;s8*st;s32 stamp;}Xf;
#ifdef MARS
extern void xface(Xf*c,const u8*vi,int n,int win);     /* fill.s: transforms what is new of a face's corners, sets near if one is too close */
#else
#define R14(a) ((s32)((u32)(a)<<2)>>16)
static void xface(Xf*c,const u8*vi,int n,int w){while(n--){int q=*vi+++w;PV*p=&c->v[q];if(c->st[q]!=c->stamp){const s16*a=c->mv[q],*m=c->m;s32 r;c->st[q]=c->stamp;
    p->z=R14(a[0]*m[0]+a[1]*m[1]+a[2]*m[2])+c->tz;p->x=R14(a[0]*m[3]+a[1]*m[4]+a[2]*m[5])+c->tx;p->y=R14(a[0]*m[6]+a[1]*m[7]+a[2]*m[8])+c->ty;
    if(p->z>=NEAR){r=DIV(c->dvd,p->z);p->sx=c->cx+F16(p->x,r);p->sy=c->hor-F16(p->y,r);}}
  if(p->z<NEAR)c->near=1;}}
#endif
/* scenery made for the endings and the map is stored at a coarser scale */
static void xcoarse(Xf*c,const u8*vi,int n,int w,int sh){while(n--){int q=*vi+++w;PV*p=&c->v[q];if(c->st[q]!=c->stamp){const s16*a=c->mv[q],*m=c->m;s32 X=a[0]<<sh,Y=a[1]<<sh,Z=a[2]<<sh,r;c->st[q]=c->stamp;
    p->z=F16(X,m[0]<<2)+F16(Y,m[1]<<2)+F16(Z,m[2]<<2)+c->tz;p->x=F16(X,m[3]<<2)+F16(Y,m[4]<<2)+F16(Z,m[5]<<2)+c->tx;p->y=F16(X,m[6]<<2)+F16(Y,m[7]<<2)+F16(Z,m[8]<<2)+c->ty;
    if(p->z>=NEAR){r=DIV(c->dvd,p->z);p->sx=c->cx+F16(p->x,r);p->sy=c->hor-F16(p->y,r);}}
  if(p->z<NEAR)c->near=1;}}
static void mesh(int id,s32 wx,s32 wy,s32 wz,s32 cs,s32 sn,int f,int recol,int lod,int flip){
  static PV v[MAXMV];static s8 st[MAXMV];static Xf c;const Mesh*m=&meshes[id];const Face*F=mfaces+m->f;const u8*o,*oe,*pc=paint[recol],*wc=mt[f];
  s32 dx=wx-cam.x,dz=wz-cam.z,bx=F16(dx,cam.cs<<2)-F16(dz,cam.sn<<2),bz=F16(dx,cam.sn<<2)+F16(dz,cam.cs<<2),by=wy-cam.y,rx,rz;int i,k,sec,sh=m->sh,win=m->win;
  if(!sh&&!cam.ps){if(bz<-6400)return;{s32 a=bx<0?-bx:bx;if(a>bz+7700)return;}}          /* behind, or well outside the view */
  {s32 ex=F16(dz,sn<<2)-F16(dx,cs<<2),ez=F16(dx,sn<<2)+F16(dz,cs<<2),a,b;if(flip)ex=-ex;a=ex<0?-ex:ex;b=ez<0?-ez:ez;while(a>100000||b>100000){a>>=2;b>>=2;}a>>=2;b>>=2;
   sec=a*64<b*13?0:a*64<b*43?1:a*64<b*96?2:a*64<b*322?3:4;if(ez>=0)sec=ex>=0?sec:-sec;else sec=ex>=0?8-sec:8+sec;sec&=15;}
  {const u16*t=mtab[m->tab+(lod<<4)+sec];o=mord+m->ord+t[0];oe=o+t[1];}
  rx=F16(cs*cam.cs+sn*cam.sn,4);rz=F16(cs*cam.sn-sn*cam.cs,4);if(mesh_half){rx>>=1;rz>>=1;}
  c.m[0]=rz;c.m[1]=0;c.m[2]=rx;c.m[3]=rx;c.m[4]=0;c.m[5]=-rz;c.m[6]=0;c.m[7]=mesh_half?8192:16384;c.m[8]=0;if(flip){c.m[0]=-rz;c.m[3]=-rx;}
  if(cam.ps){s32 pc_=cam.pc,ps=cam.ps,y=c.m[7];c.m[6]=-F16(rz,ps);c.m[8]=-F16(rx,ps);c.m[7]=F16(y,pc_);c.m[0]=F16(rz,pc_);c.m[2]=F16(rx,pc_);c.m[1]=F16(y,ps);{s32 t=by;by=F16(t,pc_)-F16(bz,ps);bz=F16(bz,pc_)+F16(t,ps);}}
  c.tz=bz;c.tx=bx;c.ty=by;c.hor=cam.hor*16;c.cx=CX*16;c.dvd=(FOC*16)<<16;c.mv=mverts+m->v;c.v=v;c.st=st;
  if(++c.stamp>127){for(i=0;i<MAXMV;i++)st[i]=0;c.stamp=1;}
  for(;o<oe;o++){const Face*g=&F[*o];const u8*vi=g->v;int n=g->n,w=g->flags&4?win:0,col=g->mat,fl=g->flags&1;PV*V=v+w;
    if(sh)xcoarse(&c,vi,n,w,sh);else xface(&c,vi,n,w);
    col=col>=192?(col&0xF0)|pc[col&15]:wc[col];
    if(c.near){V3 t[8];c.near=0;for(k=0;k<n;k++){V3*q=&t[flip?n-1-k:k];PV*p=&V[vi[k]];q->x=p->x;q->y=p->y;q->z=p->z;}poly3(t,n,col,fl);}
    else{const s32*A=&V[vi[0]].sx,*B=&V[vi[1]].sx,*C=&V[vi[2]].sx;if(fl&&(flip?away3(C,B,A):away3(A,B,C)))continue;
      if(n==4)emit4(A,B,C,&V[vi[3]].sx,col);else{s32 t[8][2];for(k=0;k<n;k++){PV*p=&V[vi[k]];t[k][0]=p->sx;t[k][1]=p->sy;}emit2(t,n,col);}}}}
static int lodof(int d){d+=detail*4;return d<13?0:d<33?1:2;}   /* d in nodes */
static int carlod(int d){d+=detail*3;return d<10?0:d<23?1:2;}
/* suspension bridge cables follow the road from tower to tower, with hangers every four nodes */
static s32 cable(const s16*q,int i){int L=(q[2]-q[1])>>2,a=q[1]+L,b=q[2]-L;s32 t;if(i<a)t=DIV((i-q[1])<<8,L);else if(i>b)t=DIV((q[2]-i)<<8,L);else{t=DIV((i-a)<<9,b-a)-256;return 819+((3405*(t*t>>8))>>8);}return 282+(((3942*t)>>8)*(141+((115*t)>>8))>>8);}
static void onroad(const Node*n,s32 u,s32 h,V3*v){s32 x=n->x+F16(u,n->cs<<2)-cam.x,z=n->z-F16(u,n->sn<<2)-cam.z;v->x=F16(x,cam.cs<<2)-F16(z,cam.sn<<2);v->z=F16(x,cam.sn<<2)+F16(z,cam.cs<<2);v->y=n->y+h-cam.y;}
static void cables(int st,int n,int e,const Node*na,const Node*nb,int f,int d){const s16*q;int g,k,col;for(q=spans[0];q[0]>=0;q+=3)if(q[0]==st&&e>q[1]&&n<q[2]){int a=n<q[1]?q[1]:n,b=e>q[2]?q[2]:e;s32 ya=cable(q,a),yb=cable(q,b);col=mt[f][mat_white];(void)nb;(void)na;
    for(g=-1;g<=1;g+=2){V3 p[4];s32 w;onroad(node_at(st,-1,a),g*1818,ya,&p[0]);onroad(node_at(st,-1,b),g*1818,yb,&p[2]);w=34+(p[0].z>0?p[0].z>>9:0);p[1]=p[0];p[3]=p[2];p[0].y-=w;p[1].y+=w;p[2].y+=w;p[3].y-=w;poly3(p,4,col,0);
      if(d<70)for(k=b-1;k>=a;k--)if(!((k-q[1])&3)){s32 h=cable(q,k);if(h<512)continue;onroad(node_at(st,-1,k),g*1818,180,&p[0]);w=14+(p[0].z>0?p[0].z>>9:0);p[1]=p[0];p[1].x+=w;p[0].x-=w;p[2]=p[1];p[3]=p[0];p[2].y+=h-180;p[3].y+=h-180;poly3(p,4,col,0);}}}}
/* point on the course: idx Q8 nodes, u Q8 metres right of centre */
static void place(int st,int b,int idx,s32 u,s32*x,s32*y,s32*z,s32*cs,s32*sn){const Node*a=node_at(st,b,idx>>8),*q=node_at(st,b,(idx>>8)+1);int f=idx&255;
  *cs=a->cs+(((q->cs-a->cs)*f)>>8);*sn=a->sn+(((q->sn-a->sn)*f)>>8);
  *x=a->x+(((q->x-a->x)*f)>>8)+F16(u,*cs<<2);*y=a->y+(((q->y-a->y)*f)>>8);*z=a->z+(((q->z-a->z)*f)>>8)-F16(u,*sn<<2);}
static void spin(s32*cs,s32*sn,int yaw){s32 c=sintab[(yaw+256)&1023],s=sintab[yaw&1023],a=*cs,b=*sn;*cs=(a*c-b*s)>>14;*sn=(b*c+a*s)>>14;}
static void drawcar(int st,const Car*c,int f,int lod){s32 x,y,z,cs,sn;place(st,c->branch,c->idx,c->u,&x,&y,&z,&cs,&sn);spin(&cs,&sn,c->yaw);mesh(c->mesh,x,y+c->hop,z,cs,sn,f,c->recol,lod,0);}
void puff(int st,int b,int idx,s32 u,s32 h,int r,int col){s32 x,y,z,cs,sn;V3 v;s32 s[2],t[8][2];int i;place(st,b,idx,u,&x,&y,&z,&cs,&sn);x-=cam.x;z-=cam.z;
  v.x=F16(x,cam.cs<<2)-F16(z,cam.sn<<2);v.z=F16(x,cam.sn<<2)+F16(z,cam.cs<<2);v.y=y+h-cam.y;if(v.z<NEAR)return;proj(&v,s);r=DIV(r*(FOC*16),v.z);
  for(i=0;i<8;i++){t[i][0]=s[0]+((sintab[(i*128+64)&1023]*r)>>14);t[i][1]=s[1]+((sintab[(i*128+320)&1023]*r)>>14);}emit2(t,8,col);}
static int segs(int st,int b,int from,int to,int cam_i,Car*cars,int nc,int cv){ /* far to near */
  static XN xa,xb;int e=to,k,first=1,step,n;XN*A=&xa,*B=&xb,*T;(void)first;
  xnode(node_at(st,b,e),B);
  while(e>from){int d=e-cam_i;step=d>92-detail*8?12:d>38-detail*6?6:3;n=((e-1)/step)*step;if(n<from)n=from;d=n-cam_i;
    {const Node*na=node_at(st,b,n);xnode(na,A);if(cv)coverage(A);ribbon(na,node_at(st,b,e),A,B,step,fogof(d),d);}
    {int any=0,j;for(j=0;j<nc;j++){int q=cars[j].idx>>8;if(cars[j].on==1&&q>=n&&q<e&&(b<0||cars[j].branch==b))any=1;}
     if(b<0)cables(st,n,e,0,0,fogof(d<0?0:d),d);
     for(k=e-1;k>=n;k--){const Node*o=node_at(st,b,k);for(j=0;j<o->on;j++){const Obj*q=&objs[o->ofirst+j];const Node*p=node_at(st,b,k+(q->org&15));s32 u=q->u*2;int dn=k-cam_i;mesh(q->mesh,p->x+F16(u,p->cs<<2),p->y+q->h*2,p->z-F16(u,p->sn<<2),p->cs,p->sn,fogof(dn),0,lodof(dn),q->org>>4);}
      if(any)for(j=0;j<nc;j++)if(cars[j].on==1&&(cars[j].idx>>8)==k&&(b<0||cars[j].branch==b))drawcar(st,&cars[j],0,carlod(k-cam_i));}}
    T=A;A=B;B=T;e=n;}
  return e;}
static const u8 gm[NTHEME]={13,11,6,13,6,7,13,11,8,8,8};
static void begin(int th,int st){int i;load_theme(th);dl.stage=st;dl.theme=th;for(i=0;i<5;i++)dl.gcol[i]=mt[i][gm[th]];}
void view_course(int st,int branch,int idx,s32 u,int roll,Car*cars,int nc,Car*hero,int eye){const Stage*S=&stages[st];int t=idx>>8,f=idx&255,i,M=S->total-1,V=130-detail*17;s32 cs=0,sn=0,x,y,z,g=0;s32 h=cam.heading;
  dl.np=dl.nxy=dl.dropped=0;dl.cover=SH;for(i=0;i<NBAND;i++)dl.bn[i]=0;begin(st,st);cam.ps=0;
  place(st,branch,idx,u,&x,&y,&z,&cs,&sn);cam.x=x;cam.y=y+eye;cam.z=z;
  /* look along the average of the next eight nodes, sliding smoothly between them */
  cs=sn=0;for(i=0;i<8;i++){const Node*n=node_at(st,branch,t+i);cs+=n->cs;sn+=n->sn;g+=n->g;}
  {const Node*a=node_at(st,branch,t),*q=node_at(st,branch,t+8);cs+=((q->cs-a->cs)*f)>>8;sn+=((q->sn-a->sn)*f)>>8;g=g*256+(q->g-a->g)*f;}
  cam.cs=cs>>3;cam.sn=sn>>3;if(roll)spin(&cam.cs,&cam.sn,roll);
  cam.hor=HOR0+hor_bias+(int)((g*(FOC*3/4))/(8*256*1000));dl.hor=cam.hor;
  /* heading in 1/1024 turns, tracked incrementally: no atan needed */
  for(i=0;i<40;i++){s32 e=(cam.sn*sintab[(h+256)&1023]-cam.cs*sintab[h&1023])>>14;if(e>300)h+=e>3000?24:e>700?6:2;else if(e<-300)h-=e<-3000?24:e<-700?6:2;else break;}
  {s32 e=(cam.sn*sintab[(h+256)&1023]-cam.cs*sintab[h&1023])>>14;cam.heading=h&1023;dl.panx=h+(e*10>>10);}   /* sub-step so the skyline glides */
  if(S->fork){ if(t+96>M){int W=V>126?126:V;for(i=0;i<2;i++){int b=branch>=0?!branch^i:i;int to=t+W+12;if(to>M+96)to=M+96;segs(st,b,t>M?t:M,to,t,cars,nc,0);}}
    if(t<M)segs(st,-1,t,t+V<M?t+V:M,t,cars,nc,1);}
  else segs(st,-1,t,t+V<M?t+V:M,t,cars,nc,1);
  if(hero)drawcar(st,hero,0,0);}
/* ---- fill */
static void span(u8*d,int n,u32 c){while(((unsigned long)d&3)&&n){*d++=c;n--;}{u32*w=(u32*)d;while(n>=16){w[0]=c;w[1]=c;w[2]=c;w[3]=c;w+=4;n-=16;}while(n>=4){*w++=c;n-=4;}d=(u8*)w;}while(n--)*d++=c;}
/* skyline rows repeat every 512 pixels; each is copied in longwords, in up to two runs, in steps of two pixels */
#ifdef MARS
extern void row0(u32*d,const u32*s,int n);extern u32 row2(u32*d,const u32*s,int n,u32 carry);   /* fill.s */
static void copyrow(u8*d_,const u8*row,int x0){u32*d=(u32*)d_;const u32*r=(const u32*)row,*q=r+(x0>>2);int n=PANOW/4-(x0>>2);
  if(!(x0&2)){if(n>=SW/4)row0(d,q,SW/4);else{row0(d,q,n);row0(d+n,r,SW/4-n);}}
  else{u32 c=*q++;n--;if(n>=SW/4)row2(d,q,SW/4,c);else{if(n)c=row2(d,q,n,c);row2(d+n,r,SW/4-n,c);}}}
#else
static void copyrow(u8*d,const u8*row,int x0){int i;for(i=0;i<SW;i++)d[i]=row[(x0+i)&(PANOW-1)];}
#endif
static void sky(const DList*L,u8*fb,int pitch,int y0,int y1){int y,hor=L->hor;const u8(*pn)[PANOW]=pano[L->stage];
  for(y=y0;y<y1;y++){u8*d=fb+y*pitch;int r=y-hor+PANOH;
    if(r<0)span(d,SW,pn[0][0]*0x01010101u);
    else if(r<PANOH)copyrow(d,pn[r],(L->panx-160)&(PANOW-2));
    else if(y<L->cover)span(d,SW,L->gcol[fogof(DIV(FOC*20/11,y-hor+1))]*0x01010101u);
    else break;}}
#ifdef MARS
extern void fill_rows(u8*row,int n,s32 xa,s32 ma,s32 xb,s32 mb,u32 col);
#endif
/* 2^32/dy: turns the slope divides of nearly every edge into one multiply */
#define RECN 640
static s32 rec[RECN];void render_init(void){int i;for(i=3;i<RECN;i++)rec[i]=0xFFFFFFFFu/(u32)i;}
/* convex fill: walk both chains down from the top vertex, one span per row */
void fill_band(const DList*L,u8*fb,int pitch,int band){const u16*o=L->bl[band],*oe=o+L->bn[band];int y0=band<<BSH,y1=y0+(1<<BSH);sky(L,fb,pitch,y0,y1);
  for(;o<oe;o++){const Poly*p=&L->p[*o];int lo=p->lo,hi=p->hi;
    {const s16(*q)[2]=(const s16(*)[2])L->xy+p->pt;int n=p->n,k,t=p->top,y,ia,ib,ea,eb;s32 xa=0,xb=0,ma=0,mb=0;u32 c=p->col*0x01010101u;u8*row;
      if(lo<y0)lo=y0;if(hi>y1)hi=y1;ia=ib=t;ea=eb=-1;y=lo;row=fb+lo*pitch;
      while(y<hi){int e;
        #define NEXT(i,ed,x,m,step) if(ed<=y){const s16*a,*b;k=n;do{if(!k--)goto done;a=q[i];i step;b=q[i];ed=(b[1]+7)>>4;}while(ed<=y);\
            {s32 dx=b[0]-a[0],dy=b[1]-a[1],f,x0;if(dy<=0){dx=0;dy=3;}  /* strip folded over a crest */e=(a[1]+7)>>4;f=(e<<4)+8-a[1];x0=(a[0]<<12)+0x8000;e=y-e;m=dy<RECN&&dy>2?F16(dx,rec[dy]):DIV(dx<<16,dy);x=x0+(m>>4)*f;if(e)x+=m*e;}}  /* always from the edge's own first row, so bands agree */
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
static int gi(char c){if(c>='A'&&c<='Z')return c-'A';if(c>='0'&&c<='9')return 26+c-'0';return c=='!'?37:c=='/'?38:c=='-'?39:c=='.'?40:36;}
void grect(u8*fb,int p,int x,int y,int w,int h,int col){u32 c=col*0x01010101u;u8*d=fb+y*p+x;if(w<=0)return;
  if(w<8)for(;h>0;h--,d+=p){u8*q=d;int n=w;do *q++=c;while(--n);}
  else for(;h>0;h--,d+=p)span(d,w,c);}
static void glyph(u8*fb,int p,int x,int y,int ch,int sc,int col){const u8*g=glyphrect[ch];int n=*g++;for(;n;n--,g+=2){int a=g[0],b=g[1];
    if(sc==1){int w=b>>4,h=b&15;u8*d=fb+(y+(a&15))*p+x+(a>>4);for(;h;h--,d+=p){u8*q=d;int k=w;do *q++=col;while(--k);}}
    else grect(fb,p,x+(a>>4)*sc,y+(a&15)*sc,(b>>4)*sc,(b&15)*sc,col);}}
void gtext(u8*fb,int p,int x,int y,const char*s,int sc,int col){for(;*s;s++,x+=6*sc){int c=gi(*s);if(c==36)continue;glyph(fb,p,x+sc,y+sc,c,sc,C_BLACK);glyph(fb,p,x,y,c,sc,col);}}
void gctext(u8*fb,int p,int y,const char*s,int sc,int col){int n=0;while(s[n])n++;gtext(fb,p,160-n*3*sc,y,s,sc,col);}
/* darkening for panels: three pixels in four. On the 32X this uses the overwrite window, where zero bytes leave the picture alone */
void gdim(u8*fb,int p,int x,int y,int w,int h){int j;x&=~3;w&=~3;for(j=0;j<h;j++){
#ifdef MARS
    u32 c=(j&1)?0x08080808:(j&2)?0x08000800:0x00080008,*d=(u32*)(fb+0x20000+(y+j)*p+x);int n=w>>2;do *d++=c;while(--n);
#else
    int i;for(i=0;i<w;i++)if((j&1)||(i&1)==!(j&2))fb[(y+j)*p+x+i]=C_BLACK;
#endif
  }}
/* slanted, extruded title lettering */
void glogo(u8*fb,int p,int x,int y,const char*s,int sc,int col,int side){int e;for(;*s;s++,x+=6*sc)for(e=5;e>=0;e--){const u8*g=glyphrect[gi(*s)];int n=*g++;if(e==1||e==2||e==4)continue;
    for(;n;n--,g+=2){int a=g[0],b=g[1],r=a&15,h=b&15,rr;if(b>>4>1)grect(fb,p,x+e+(a>>4)*sc+(6-r)*sc/4,y+e+r*sc,(b>>4)*sc,h*sc,e?side:r<3?col:1);
      else for(rr=r;rr<r+h;rr++)grect(fb,p,x+e+(a>>4)*sc+(6-rr)*sc/4,y+e+rr*sc,(b>>4)*sc,sc,e?side:rr<3?col:1);}}}
void draw_player(int st,const Car*c){drawcar(st,c,0,0);}

/* ---- free camera */
void scene_begin(int th,int st,int hor,s32 x,s32 y,s32 z,int heading,int pitch){int i;dl.np=dl.nxy=dl.dropped=0;dl.cover=SH;for(i=0;i<NBAND;i++)dl.bn[i]=0;begin(th,st);
  cam.x=x;cam.y=y;cam.z=z;cam.sn=sintab[heading&1023];cam.cs=sintab[(heading+256)&1023];cam.ps=sintab[pitch&1023]<<2;cam.pc=sintab[(pitch+256)&1023]<<2;cam.heading=heading&1023;cam.hor=hor;dl.panx=heading&1023;dl.hor=th==8?-2000:hor;}
void scene_mesh(int id,s32 x,s32 y,s32 z,int yaw,int lod,int recol){mesh(id,x,y,z,sintab[(yaw+256)&1023],sintab[yaw&1023],0,recol,lod,0);}
static int spt(s32 x,s32 y,s32 z,V3*v,s32*s){x-=cam.x;z-=cam.z;y-=cam.y;v->x=F16(x,cam.cs<<2)-F16(z,cam.sn<<2);v->z=F16(x,cam.sn<<2)+F16(z,cam.cs<<2);v->y=y;if(cam.ps){s32 Y=y;v->y=F16(Y,cam.pc)-F16(v->z,cam.ps);v->z=F16(v->z,cam.pc)+F16(Y,cam.ps);}if(v->z<NEAR)return 0;proj(v,s);return 1;}
int scene_pt(s32 x,s32 y,s32 z,int*sx,int*sy){V3 v;s32 s[2];if(!spt(x,y,z,&v,s))return 0;*sx=s[0]>>4;*sy=s[1]>>4;return 1;}
static void disc(const s32*s,int r,int col){s32 t[8][2];int i;for(i=0;i<8;i++){t[i][0]=s[0]+((sintab[(i*128+64)&1023]*r)>>14);t[i][1]=s[1]+((sintab[(i*128+320)&1023]*r)>>14);}emit2(t,8,col);}
void scene_disc(s32 x,s32 y,s32 z,int r,int col){V3 v;s32 s[2];if(spt(x,y,z,&v,s))disc(s,DIV(r*(FOC*16),v.z),col);}
void scene_quad(int x0,int y0,int x1,int y1,int col){s32 t[4][2]={{x0*16,y0*16},{x1*16,y0*16},{x1*16,y1*16},{x0*16,y1*16}};emit2(t,4,col);}
