// models, scenery placement, scenes and palettes -> ROM tables for the real-time 32X renderer.  runs on the build host
#include "r3d.h"
#include "models.h"
#include "cars3d.h"
#include "types.h"
#include <cstdint>
typedef uint16_t u16;
static FILE*fo;
// ---------------------------------------------------------------- mesh building: for 16 directions and 3 distances, which faces show and in what order to paint them
struct Face{u8 n,mat,flags,v[8];};struct MeshO{int nv[3],nf,v,f,tab,sh;float z0;string name;set<int> mats;};
static vector<array<int16_t,3>> mv;static vector<Face> mf;static vector<MeshO> ms;static vector<u8> ord_;static vector<array<u16,2>> otab;
struct Pol{vector<V> p;Mat m;float bias;V n;int flags;};
static vector<Pol> pols;
#define RS 220
struct View{V e;float yaw,pitch;float area;/*0: fit*/};
struct Hit{float iz;int f;};static vector<Hit> hit[RS*RS];
static int matid(const Pol&q){V ce=v3(0,0,0);for(auto&v:q.p)ce=ce+v*(1.f/q.p.size());V keep=eye;if(q.flags&1)eye=ce+q.n*30+v3(0,8,-6);int c=shade(q.m,q.n,ce);eye=keep;if(c>=0x2000000)return c-0x2000000;if(c&0x80&&q.m.ramp>=0&&q.m.ramp<1000)return 192+((c>>4&3)<<4)+(c&15);return c+16;} // 0-31 ground, 32.. model colours, 192.. car paint
// rasterise all polygons from one eye; returns true pixels per sample at the game's focal length
static float cast(V e,V look,float fov){for(auto&h:hit)h.clear();V fw=norm(look-e),rt=norm(cross(v3(0,1,0),fw)),up=cross(fw,rt);float F=RS/2/fov;
  for(size_t f=0;f<pols.size();f++){vector<V> w;for(auto&q:pols[f].p){V d=q-e;w.push_back({dot(d,rt),dot(d,up),dot(d,fw)});}vector<V> c;const float N=.4f;for(size_t i=0;i<w.size();i++){V a=w[i],b=w[(i+1)%w.size()];if(a.z>=N)c.push_back(a);if((a.z>=N)!=(b.z>=N)){float t=(N-a.z)/(b.z-a.z);c.push_back(a+(b-a)*t);}}
    for(size_t k=2;k<c.size();k++){V t[3]={c[0],c[k-1],c[k]};float X[3],Y[3],Z[3];for(int i=0;i<3;i++)X[i]=RS/2+F*t[i].x/t[i].z,Y[i]=RS/2-F*t[i].y/t[i].z,Z[i]=1/t[i].z;float ar=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]);if(fabsf(ar)<1e-6f)continue;
      int y0=max(0,(int)ceilf(min(Y[0],min(Y[1],Y[2]))-.5f)),y1=min(RS-1,(int)floorf(max(Y[0],max(Y[1],Y[2]))-.5f)),x0=max(0,(int)ceilf(min(X[0],min(X[1],X[2]))-.5f)),x1=min(RS-1,(int)floorf(max(X[0],max(X[1],X[2]))-.5f));
      for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float px=x+.5f,py=y+.5f,v=((px-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(py-Y[0]))/ar,u=((X[1]-X[0])*(py-Y[0])-(px-X[0])*(Y[1]-Y[0]))/ar,s=1-u-v;if(u<0||v<0||s<0)continue;float iz=(s*Z[0]+v*Z[1]+u*Z[2])*pols[f].bias;auto&h=hit[y*RS+x];if(!h.empty()&&h.back().f==(int)f)continue;h.push_back({iz,(int)f});}}}
  return (212/F)*(212/F);}
static int over=0;
static int finish(const char*name,float eyeh,bool wide,float D0,int sh=0,const vector<pair<V,V>>*fixed=0){ // cap -> mesh
  pols.clear();V lo={1e9,1e9,1e9},hi={-1e9,-1e9,-1e9};for(auto&c:cap){V n=norm(fnorm(c.p));pols.push_back({c.p,{},c.bias,n,0});for(auto&q:c.p){lo={min(lo.x,q.x),min(lo.y,q.y),min(lo.z,q.z)};hi={max(hi.x,q.x),max(hi.y,q.y),max(hi.z,q.z)};}}
  for(size_t i=0;i<pols.size();i++)pols[i].m=capm[i];
  int F=pols.size();V ce={0,(max(lo.y,-.3f)+hi.y)/2,0};if(!fixed)ce=v3((lo.x+hi.x)/2,ce.y,(lo.z+hi.z)/2);float R=0;for(auto&p:pols)for(auto&q:p.p)R=max(R,sqrtf(dot(q-ce,q-ce)));
  int nl=fixed?1:3,ns=fixed?1:16;bool car=D0<10;float D[3][2]={{max(D0,R*1.15f),max(D0,R)*2.f},{car?22.f:32.f,car?40.f:60.f},{car?55.f:90.f,car?110.f:160.f}};static const float mina[3]={1.3f,2.0f,2.2f};
  vector<vector<map<int,map<int,int>>>> W(nl,vector<map<int,map<int,int>>>(ns));vector<vector<vector<float>>> A(nl,vector<vector<float>>(ns,vector<float>(F,0)));vector<long> fr(F,0),bk(F,0);
  // pass 0 finds which side of each face is ever seen, pass 1 collects the painting order
  for(int pass=0;pass<2;pass++){for(int l=0;l<nl;l++)for(int s=0;s<ns;s++){vector<pair<V,V>> vs;if(fixed)vs=*fixed;else for(int d=0;d<2;d++)for(int a=-1;a<=1;a++){float t=s*.3927f+a*.17f;V e={ce.x+D[l][d]*sinf(t),eyeh,ce.z-D[l][d]*cosf(t)};vs.push_back({e,ce});if(wide&&d==0&&l==0)vs.push_back({{e.x,eyeh*.62f,e.z},ce});}
      for(auto&v:vs){float dist=sqrtf(dot(v.second-v.first,v.second-v.first));float px=cast(v.first,v.second,fixed?.8f:min(1.2f,R/dist*1.1f));vector<float> cnt(F,0);
        for(auto&h:hit){if(h.empty())continue;int t=-1;float b=-1;for(auto&q:h){V d=v.first-pols[q.f].p[0];bool front=dot(d,pols[q.f].n)>0;if((pols[q.f].flags&1)&&!front)continue;if(q.iz>b)b=q.iz,t=q.f;}if(t<0)continue;
          V d=v.first-pols[t].p[0];if(!pass)(dot(d,pols[t].n)>0?fr:bk)[t]++;else{cnt[t]++;for(auto&q:h)if(q.f!=t&&!((pols[q.f].flags&1)&&dot(v.first-pols[q.f].p[0],pols[q.f].n)<=0))W[l][s][t][q.f]++;}}
        if(pass)for(int f=0;f<F;f++)A[l][s][f]=max(A[l][s][f],cnt[f]*px);}}
    if(!pass)for(int f=0;f<F;f++){if(bk[f]>fr[f]){reverse(pols[f].p.begin(),pols[f].p.end());pols[f].n=pols[f].n*-1;swap(bk[f],fr[f]);}if(bk[f]*50<fr[f])pols[f].flags|=1;}}
  MeshO M;M.name=name;M.sh=sh;M.f=mf.size();M.v=mv.size();M.tab=otab.size();M.nf=0;M.z0=lo.z;vector<int> fid(F,-1);vector<int> used;map<array<int16_t,3>,int> vid;int base=ord_.size();map<vector<u8>,int> seen;int win=0,wb=0;
  for(int l=0;l<3;l++){for(int s=0;s<16;s++){int L=min(l,nl-1),S_=min(s,ns-1);if(fixed&&(l||s)){otab.push_back(otab[M.tab]);continue;}
      vector<int> fs;for(int f=0;f<F;f++)if(A[L][S_][f]>=(fixed?.12f:mina[l]))fs.push_back(f);
      auto&w=W[L][S_];int n=fs.size();vector<char> done(F,1);for(int f:fs)done[f]=0;vector<int> o;vector<long> in(F,0);for(int t:fs)for(auto&q:w[t])if(!done[q.first])in[t]+=q.second;
      while((int)o.size()<n){int b=-1;for(int f:fs)if(!done[f]&&(b<0||in[f]<in[b]))b=f;done[b]=1;o.push_back(b);for(int t:fs)if(!done[t]){auto i=w[t].find(b);if(i!=w[t].end())in[t]-=i->second;}}
      vector<u8> ol;for(int f:o){if(fid[f]<0){fid[f]=M.nf++;used.push_back(f);if(vid.size()>248&&!win){win=1;wb=mv.size()-M.v;vid.clear();}Face g={};g.n=pols[f].p.size();g.mat=matid(pols[f]);M.mats.insert(g.mat);g.flags=pols[f].flags|win<<2;for(size_t i=0;i<pols[f].p.size();i++){V q=pols[f].p[i]*(256.f/(1<<sh));auto c=[&](float x){if(fabsf(x)>32767){fprintf(stderr,"%s: vertex out of range\n",name);exit(1);}return (int16_t)lrintf(x);};array<int16_t,3> k={c(q.x),c(q.y),c(q.z)};auto it=vid.find(k);if(it==vid.end()){it=vid.insert({k,(int)vid.size()}).first;mv.push_back(k);}if(it->second==256)fprintf(stderr,"%s: too many vertices\n",name),over=1;g.v[i]=it->second;}mf.push_back(g);if(M.nf==256)fprintf(stderr,"%s: too many faces\n",name),over=1;}ol.push_back(fid[f]);}
      int at;auto it=seen.find(ol);if(it==seen.end()){at=ord_.size()-base;seen[ol]=at;ord_.insert(ord_.end(),ol.begin(),ol.end());}else at=it->second;otab.push_back({(u16)at,(u16)ol.size()});}
    }
  for(int l=0;l<3;l++)M.nv[l]=mv.size()-M.v;
  M.tab=M.tab|0;int b2=base;M.sh=sh;ms.push_back(M);extern vector<int> obase,wbase;obase.push_back(b2);wbase.push_back(wb);auto av=[&](int l){int n=0;for(int s=0;s<16;s++)n+=otab[M.tab+l*16+s][1];return n/16;};fprintf(stderr,"%-11s faces %3d/%3d  v %3d/%3d/%3d  drawn %d/%d/%d\n",name,M.nf,F,M.nv[0],M.nv[1],M.nv[2],av(0),av(1),av(2));cap.clear();capm.clear();return ms.size()-1;}
vector<Mat> capm;vector<int> obase,wbase;
static void put0(){place(v3(0,0,0));rl=0;BI=1;MX=1;}
// tunnel mouth at the end of a branch, in the branch's own axes: painted strictly in this order
static void tunnel(int st,int sg,float in){Mat R=GRD(st==2?15:st==4?14:12),T=GRD(st<2?11:st==2?31:30),W_=GRD(1),K=GRD(0),D=GRD(24);in+=.1f;float xl=sg<0?-70:-in,xr=sg<0?in:70;auto q=[&](float a,float b,float c,float d,float e,float f,float g,float h,const Mat&m,float z){quad({a,b,z},{c,d,z},{e,f,z},{g,h,z},m);};
  q(xl,0,xr,0,xr,18,xl,13,R,0);q(max(xl,-24.f),13,min(xr,24.f),13,min(xr,13.f),24,max(xl,-13.f),24,R,0);for(int i=0;i<6;i++){float a=-40+i*14;if(a<xl||a+9>xr)continue;q(a,0,a+5,0,a+9,11+i%2*5,a+6,12,T,-.05f);}
  float w=8.7f;q(-w,0,w,0,w,5.6f,-w,5.6f,W_,-.1f);q(-w,5.6f,w,5.6f,w*.6f,9.2f,-w*.6f,9.2f,W_,-.1f);w=7.5f;q(-w,0,w,0,w,5.3f,-w,5.3f,K,-.15f);q(-w,5.3f,w,5.3f,w*.58f,8.1f,-w*.58f,8.1f,K,-.15f);
  quad({-7.4f,0,0},{7.4f,0,0},{5,0,16},{-5,0,16},D);for(int k=4;k>0;k--)for(int s=-1;s<=1;s+=2){float z=k*4,x=s*5.2f;quad({x-.5f,4.6f,z},{x+.5f,4.6f,z},{x+.5f,4.95f,z},{x-.5f,4.95f,z},F1(0xfcfcb4));}}
static void ordered(const char*n){ // keep the capture order
  MeshO M;M.name=n;M.sh=0;M.f=mf.size();M.v=mv.size();M.tab=otab.size();M.nf=cap.size();M.z0=0;map<array<int16_t,3>,int> vid;int base=ord_.size();for(size_t f=0;f<cap.size();f++){Pol p={cap[f].p,capm[f],1,norm(fnorm(cap[f].p)),0};Face g={};g.n=p.p.size();g.mat=matid(p);M.mats.insert(g.mat);for(int i=0;i<g.n;i++){V q=p.p[i]*256;array<int16_t,3> k={(int16_t)lrintf(q.x),(int16_t)lrintf(q.y),(int16_t)lrintf(q.z)};auto it=vid.find(k);if(it==vid.end()){it=vid.insert({k,(int)vid.size()}).first;mv.push_back(k);}g.v[i]=it->second;}mf.push_back(g);ord_.push_back(f);}
  for(int i=0;i<48;i++)otab.push_back({0,(u16)M.nf});for(int l=0;l<3;l++)M.nv[l]=vid.size();ms.push_back(M);obase.push_back(base);wbase.push_back(0);cap.clear();capm.clear();}
// ---------------------------------------------------------------- courses
struct Out{int32_t x,y,z,cs,sn,k,g,hw,dash,mg;int16_t u[14],h[14];uint8_t mat[16];float lim,whw;};
struct Course{int M,fork,cnt,br;char name[32];vector<Out> n;};static Course cs_[8];
struct Ob{int at;float u,h;int mesh,flip,org;};
static float ground(const Out&o,float u,int*mat){float x=u*128;for(int j=0;j<13;j++)if(x<=o.u[j+1]&&x>=o.u[j]){float t=o.u[j+1]>o.u[j]?(x-o.u[j])/float(o.u[j+1]-o.u[j]):0;*mat=o.mat[j]&15;return (o.h[j]+(o.h[j+1]-o.h[j])*t)/128;}*mat=-1;return 0;}
// ---------------------------------------------------------------- palettes
struct Want{float c[3];double w;int fog,id;};
static float lev(int v){return v*255.f/7;}
enum{NTH=11};   // themes: 8 courses, map, two ending scenes
static u8 lut[NTH][5][192];static u8 tpal_[NTH][256][3];
static void theme(int t,const set<int>&ids,const map<int,double>&wt,const float base[16][3],const u8*skyp,const u8*fogc,int nfog){
  u8(*P)[3]=tpal_[t];memset(P,0,768);
  static const u8 hud[16][3]={{0,0,0},{250,250,250},{255,214,60},{240,60,40},{120,250,190},{190,255,220},{60,190,170},{60,90,170},{8,6,16},{150,24,40},{236,240,244},{190,196,206},{255,150,50},{90,96,110},{30,40,90},{255,120,190}};
  memcpy(P,hud,sizeof hud);int first=16;if(skyp){memcpy(P[16],skyp,56*3);first=72;}
  vector<Want> w;for(int f=0;f<nfog;f++)for(int id:ids){if(id>=192)continue;float c[3];for(int k=0;k<3;k++){if(id<32)c[k]=base[id&15][k]*(id&16?.64f:1);else c[k]=rgbs[id-32]>>(16-8*k)&255;static const float fg[5]={0,.16f,.34f,.52f,.70f};c[k]+=(fogc[k]-c[k])*fg[f];}auto it=wt.find(id);w.push_back({{c[0],c[1],c[2]},(it==wt.end()?1:it->second)*(f==0?1.5:1),f,id});}
  int K=192-first;vector<array<float,3>> c;auto ds=[](const float*a,const float*b){float r=a[0]-b[0],g=a[1]-b[1],l=a[2]-b[2];return .30f*r*r+.59f*g*g+.20f*l*l;};
  while((int)c.size()<K){double be=.5;int bi=-1;for(size_t i=0;i<w.size();i++){float d=1e9;for(auto&q:c)d=min(d,ds(w[i].c,q.data()));if(d*w[i].w>be)be=d*w[i].w,bi=i;}if(bi<0)break;c.push_back({w[bi].c[0],w[bi].c[1],w[bi].c[2]});}
  for(int it=0;it<25;it++){vector<array<double,4>> s(c.size(),{0,0,0,0});for(auto&q:w){int b=0;for(size_t i=1;i<c.size();i++)if(ds(q.c,c[i].data())<ds(q.c,c[b].data()))b=i;for(int k=0;k<3;k++)s[b][k]+=q.c[k]*q.w;s[b][3]+=q.w;}for(size_t i=0;i<c.size();i++)if(s[i][3]>0)for(int k=0;k<3;k++)c[i][k]=s[i][k]/s[i][3];}
  for(size_t i=0;i<c.size();i++)for(int k=0;k<3;k++)P[first+i][k]=(u8)(roundf(c[i][k]/255*31)*255/31);
  double e=0;for(auto&q:w){int b=0;for(size_t i=1;i<c.size();i++)if(ds(q.c,c[i].data())<ds(q.c,c[b].data()))b=i;lut[t][q.fog][q.id]=first+b;e=max(e,(double)ds(q.c,c[b].data()));}
  for(int f=nfog;f<5;f++)memcpy(lut[t][f],lut[t][nfog-1],192);
  // car paint, four lights each
  static const int CP[16][3]={{14,14,22},{46,48,66},{50,86,140},{230,40,28},{255,176,40},{128,132,144},{200,204,212},{240,238,224},{252,186,36},{70,96,214},{20,214,172},{250,250,250},{18,18,28},{170,176,188},{190,196,206},{238,90,40}};
  static const float g[4]={1.16f,1,.76f,.54f};for(int s=0;s<4;s++)for(int m=0;m<16;m++)for(int k=0;k<3;k++){float x=CP[m][k]*g[s]+(s==0?10:0);if(m==4||m==0||m==12)x=CP[m][k];if(m==2&&s==0)x+=30;P[192+s*16+m][k]=(u8)clampf(x,0,255);}
  fprintf(stderr,"theme %d: %zu colours wanted, %zu used, worst error %.0f\n",t,w.size(),c.size(),sqrt(e));}
// ---------------------------------------------------------------- scenes
static void flat(float z0,float z1,float xa,float xb,float xc,float xd,int c,float y=0){quad({xa,y,z0},{xb,y,z0},{xd,y,z1},{xc,y,z1},C(c,0,1));}
#include "scenes.h"
int main(){
  static const char*const veh[]={"tern","skua","plover"};
  BEV=1;for(int m=0;m<3;m++){put0();hero(m,0);finish(veh[m],3.4f,true,9);}
  void(*tf[6])()={hatch,van,truck,bus,bike,rival};static const char*const tn[6]={"hatch","van","truck","bus","bike","rival"};
  WN=6;RIMS=false;for(int k=0;k<6;k++){put0();BEV=k==5?1:.8f;tf[k]();finish(tn[k],3.4f,false,9);}
  int M0=ms.size();vector<int> mid(objs.size(),-1);
  for(size_t i=0;i<objs.size();i++){string n=objs[i].n;if(n.substr(0,6)=="PORTAL"||n=="BARN")continue;put0();objs[i].f();mid[i]=finish(objs[i].n,3.4f,false,12);}
  int spn=ms.size();
  for(int s=0;s<8;s++){char nm[64];sprintf(nm,"gen/nodes%d.bin",s);FILE*f=fopen(nm,"rb");if(!f)return 1;Course&c=cs_[s];int hd[4];fread(hd,4,4,f);c.M=hd[0];c.fork=hd[1];c.cnt=hd[2];c.br=hd[3];fread(c.name,1,32,f);c.n.resize(c.cnt+(c.fork?2*(c.br+1):0));fread(c.n.data(),sizeof(Out),c.n.size(),f);fclose(f);}
  int tun[8][2];for(int s=0;s<8;s++)if(cs_[s].fork)for(int b=0;b<2;b++){put0();const Out&o=cs_[s].n[cs_[s].cnt+b*(cs_[s].br+1)+cs_[s].br];tunnel(s,b?1:-1,fabsf(o.lim));tun[s][b]=ms.size();ordered("tunnel");}
  int mapm=ms.size();scene_map();int mapn=ms.size()-mapm;int ea=ms.size();scene_a();int eb=ms.size();scene_b();int ee=ms.size();
  // ---- nodes
  fo=fopen("gen/course.c","w");fprintf(fo,"#include \"../core/types.h\"\nconst Node nodes[]={\n");int nn=0,no=0;string so,ss,sp;vector<set<int>> used(NTH);vector<map<int,double>> wt(NTH);
  for(int s=0;s<8;s++){Course&c=cs_[s];vector<vector<Ob>> at(c.n.size());char nm[64];sprintf(nm,"gen/objs%d.txt",s);FILE*f=fopen(nm,"r");int n,fl;char on[32];float u,h;int put=0,skip=0;int cm=c.M-c.M%6;
    while(fscanf(f,"%d %31s %f %f %d",&n,on,&u,&h,&fl)==5){int id=-1;for(size_t i=0;i<objs.size();i++)if(!strcmp(objs[i].n,on))id=mid[i];if(id<0){fprintf(stderr,"no model %s\n",on);return 1;}
      int b0=0,i=n,b=0;bool sign=!strcmp(on,"FORKSIGN");if(c.fork&&n>cm){int j=n-cm+(c.M-cm>2?0:0);b=u>0;if(j>=c.br-2)continue;b0=c.cnt+b*(c.br+1);i=b0+j;}else if(i>=c.cnt)continue;
      const Out&o=c.n[i];float extra=o.whw-5;if(sign)u=-o.lim;else if(fabsf(u)>5.7f&&id!=mid[0]+0)u+=u>0?extra:-extra;
      int m;float g=ground(o,u,&m);bool gate=!strcmp(on,"GPOST")||!strcmp(on,"GSTART")||!strcmp(on,"GFINISH")||!strcmp(on,"PYLON");if(m<0&&!sign){skip++;continue;}if(gate||sign)g=0;
      int off=max(-2,min(0,(int)floorf(ms[id].z0/2.2f)));if(gate)off=0;int a=max(b0,i+off);if(strcmp(on,"BOAT_A")==0)g=max(g,-6.f);at[a].push_back({a,u,g,id,fl,i-a});put++;for(int q:ms[id].mats){used[s].insert(q);wt[s][q]+=.05;}}fclose(f);
    if(c.fork)for(int b=0;b<2;b++){int i=c.cnt+b*(c.br+1)+c.br-1;at[i].insert(at[i].begin(),{i,0,0,tun[s][b],0,1});for(int q:ms[tun[s][b]].mats)used[s].insert(q);}
    for(size_t i=0;i<c.n.size();i++){Out&o=c.n[i];int f0=no;stable_sort(at[i].begin(),at[i].end(),[](const Ob&a,const Ob&b){return a.org>b.org||(a.org==b.org&&fabsf(a.u)>fabsf(b.u));});
      for(auto&q:at[i]){char t[96];sprintf(t,"{%ld,%ld,%d,%d},",lrintf(q.u*128),lrintf(q.h*128),q.mesh,q.org|q.flip<<4);so+=t;no++;}so+="\n";
      fprintf(fo,"{%d,%d,%d,%d,%d,{",o.x,o.y,o.z,o.cs,o.sn);for(int j=0;j<14;j++)fprintf(fo,"%d,",o.u[j]);fprintf(fo,"},{");for(int j=0;j<14;j++)fprintf(fo,"%d,",o.h[j]);fprintf(fo,"},{");for(int j=0;j<13;j++){fprintf(fo,"%d,",o.mat[j]);used[s].insert(o.mat[j]);wt[s][o.mat[j]]+=j==6?.02:.006;}
      fprintf(fo,"},%d,%d,%d,%d,%d,%d,%d},\n",o.k,o.g,o.hw,f0,no-f0,o.dash,o.mg);if(no-f0>255)return 1;}
    if(c.n.size()>1088){fprintf(stderr,"raise MAXNODE\n");return 1;}
    char t[200];sprintf(t,"{%d,%d,%d,%d,%d,\"%s\"},\n",c.fork?c.M:c.M-20,c.fork,c.fork?c.br-1:0,c.cnt,nn,c.name);ss+=t;nn+=c.n.size();
    sprintf(nm,"gen/spans%d.txt",s);f=fopen(nm,"r");int a,b,k=0;fscanf(f,"%d %d",&a,&b);while(fscanf(f,"%d %d",&a,&b)==2){char q[40];sprintf(q,"{%d,%d,%d},",s,a,b);sp+=q;k++;}fclose(f);
    if(k)for(int q:{32+0})(void)q;fprintf(stderr,"stage %d: %d models placed, %d dropped\n",s,put,skip);}
  fprintf(fo,"};\nconst Stage stages[8]={\n%s};\nconst Obj objs[]={\n%s};\nconst s16 spans[][3]={%s{-1,0,0}};\n",ss.c_str(),so.c_str(),sp.c_str());
  // ---- palettes
  int white=32+rgbid(0xfcfcfc)-16;static const int GM[16]={15,2,0,0,12,12,4,5,1,3,6,7,11,8,9,10};u8 tp[8][16][3];{FILE*f=fopen("gen/tpal.bin","rb");fread(tp,1,sizeof tp,f);fclose(f);}
  string sk;static u8 sky[8][112*512+56*3+6];for(int s=0;s<8;s++){char nm[64];sprintf(nm,"gen/sky%d.bin",s);FILE*f=fopen(nm,"rb");if(fread(sky[s],1,sizeof sky[s],f)!=sizeof sky[s])return 1;fclose(f);}
  static const u8 gm[8]={13,11,6,13,6,7,13,11};for(int s=0;s<8;s++){used[s].insert(gm[s]);used[s].insert(1);used[s].insert(white);used[s].insert(7);used[s].insert(8);}
  extern set<int> need[3];for(int i=0;i<ea;i++)if(i>=mapm)for(int q:ms[i].mats)used[8].insert(q);
  for(int i=ea;i<eb;i++)for(int q:ms[i].mats)used[9].insert(q);for(int i=eb;i<ee;i++)for(int q:ms[i].mats)used[10].insert(q);for(auto&p:propsA)for(int q:ms[p.mesh+M0].mats)used[9].insert(q);for(auto&p:propsB)for(int q:ms[p.mesh+M0].mats)used[10].insert(q);
  for(int t=0;t<NTH;t++){int s=t<8?t:t==9?5:t==10?6:-1;float base[16][3]={{0}};if(s>=0)for(int i=0;i<16;i++)for(int k=0;k<3;k++)base[i][k]=lev(tp[s][GM[i]][k]);if(s>=0){used[t].insert(gm[s]);used[t].insert(8);used[t].insert(1);}else{base[8][0]=0x18;base[8][1]=0x68;base[8][2]=0xb0;used[t].insert(8);}
    static const u8 nof[3]={0x18,0x68,0xb0};theme(t,used[t],wt[t],base,s>=0?sky[s]+112*512:0,s>=0?sky[s]+112*512+168:nof,t<8?5:1);}
  // white of the cables, and smoke/dust, by role
  fprintf(fo,"const u8 mat_white=%d;\nconst u8 lut[%d][5][192]={\n",white,NTH);for(int t=0;t<NTH;t++){fprintf(fo,"{");for(int f=0;f<5;f++){fprintf(fo,"{");for(int i=0;i<192;i++)fprintf(fo,"%d,",lut[t][f][i]);fprintf(fo,"},");}fprintf(fo,"},\n");}
  fprintf(fo,"};\nconst u8 stage_pal[%d][256][3]={\n",NTH);for(int t=0;t<NTH;t++){fprintf(fo,"{");for(int i=0;i<256;i++)fprintf(fo,"{%d,%d,%d},",tpal_[t][i][0],tpal_[t][i][1],tpal_[t][i][2]);fprintf(fo,"},\n");}
  fprintf(fo,"};\nconst u8 pano[8][PANOH][PANOW] __attribute__((aligned(4)))={\n");for(int s=0;s<8;s++){fprintf(fo,"{");for(int y=0;y<112;y++){fprintf(fo,"{");for(int x=0;x<512;x++)fprintf(fo,"%d,",sky[s][y*512+x]+16);fprintf(fo,"},\n");}fprintf(fo,"},\n");}
  // ---- meshes
  fprintf(fo,"};\nconst Mesh meshes[]={\n");for(size_t i=0;i<ms.size();i++)fprintf(fo,"{%d,%d,%d,%d,%d,%d,%d,%d},/*%zu %s*/\n",wbase[i],ms[i].nv[0],0,ms[i].sh,ms[i].v,ms[i].f,obase[i],ms[i].tab,i,ms[i].name.c_str());
  fprintf(fo,"};\nconst s16 mverts[][3]={\n");for(auto&q:mv)fprintf(fo,"{%d,%d,%d},\n",q[0],q[1],q[2]);fprintf(fo,"};\nconst Face mfaces[]={\n");for(auto&q:mf){fprintf(fo,"{%d,%d,%d,{",q.n,q.mat,q.flags);for(int k=0;k<8;k++)fprintf(fo,"%d,",q.v[k]);fprintf(fo,"}},\n");}
  fprintf(fo,"};\nconst u8 mord[]={");for(size_t i=0;i<ord_.size();i++)fprintf(fo,"%d,%s",ord_[i],i%64==63?"\n":"");fprintf(fo,"};\nconst u16 mtab[][2]={\n");for(auto&q:otab)fprintf(fo,"{%d,%d},",q[0],q[1]);
  fprintf(fo,"};\nconst Prop props_a[]={");for(auto&p:propsA)fprintf(fo,"{%ld,%ld,%d,%d},",lrintf(p.x*256),lrintf(p.z*256),p.yaw,p.mesh+M0);fprintf(fo,"{0,0,0,0}};\nconst Prop props_b[]={");for(auto&p:propsB)fprintf(fo,"{%ld,%ld,%d,%d},",lrintf(p.x*256),lrintf(p.z*256),p.yaw,p.mesh+M0);
  fprintf(fo,"{0,0,0,0}};\nconst s16 sintab[1024]={");for(int i=0;i<1024;i++)fprintf(fo,"%ld,",lrintf(16384*sinf(i*6.2831853f/1024)));fprintf(fo,"};\n");fclose(fo);
  fo=fopen("gen/meshid.h","w");fprintf(fo,"/* made by tools/bake.cpp */\nenum{MESH_HERO=0,MESH_TRAFFIC=3,MESH_RIVAL=8,MESH_SCENERY=%d,MESH_MAP=%d,MESH_MAPN=%d,MESH_ENDA=%d,MESH_ENDAN=%d,MESH_ENDB=%d,MESH_ENDBN=%d};\n#define NTHEME %d\n",M0,mapm,mapn,ea,eb-ea,eb,ee-eb,NTH);fclose(fo);(void)spn;
  fprintf(stderr,"nodes %d objects %d meshes %zu verts %zu faces %zu order %zu colours %zu; rom ~%zu KB\n",nn,no,ms.size(),mv.size(),mf.size(),ord_.size(),rgbs.size(),(nn*96+no*8+ms.size()*24+mv.size()*6+mf.size()*11+ord_.size()+otab.size()*4+8*112*512+NTH*(960+768))/1024);return 0;}
