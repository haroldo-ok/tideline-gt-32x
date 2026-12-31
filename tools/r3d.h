// same modelling calls as the Genesis version's r3d.h, but polygons are captured for the real-time renderer instead of drawn
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <functional>
#include <array>
using namespace std;
struct V{float x,y,z;};
static V v3(float x,float y,float z){return{x,y,z};}
static V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
static V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
static V operator*(V a,float k){return{a.x*k,a.y*k,a.z*k};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V norm(V a){float l=sqrtf(dot(a,a));return l<1e-9f?a:a*(1/l);}
static float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
typedef unsigned char u8;
struct Mat{float r,g,b;int ramp;float gloss,glow;};       // ramp: -1 plain colour, <1000 car paint, <2000 two tones, 2000+ ground colour
static Mat C(int hex,float gloss=0,float glow=0){return{(hex>>16&255)/255.f,(hex>>8&255)/255.f,(hex&255)/255.f,-1,gloss,glow};}
static Mat RAMP(int id){Mat m={0,0,0,id,0,0};return m;}
static Mat GRD(int m){return RAMP(2000+m);}
static vector<array<int,2>> tones;static vector<vector<int>> ramps;
static V LIGHT=norm(v3(-.45f,.62f,-.72f));
struct Cap{vector<V> p;float bias;};
static vector<Cap> cap;extern vector<Mat> capm;   // a face's colour is settled later, once its visible side is known
static vector<int> rgbs;static V eye={0,4,-30};
static int rgbid(int c){for(size_t i=0;i<rgbs.size();i++)if(rgbs[i]==c)return 16+i;rgbs.push_back(c);return 15+rgbs.size();}
static int shade(const Mat&m,V n,V p){if(dot(n,norm(eye-p))<0)n=n*-1;float d=dot(n,LIGHT);
  if(m.ramp>=2000)return 0x2000000+m.ramp-2000;
  if(m.ramp>=1000)return rgbid(tones[m.ramp-1000][d>.45f]);
  if(m.ramp>=0){V h=norm(LIGHT+norm(eye-p));float s=clampf((d*.5f+.5f)*.95f+powf(max(0.f,dot(n,h)),18)*.35f,0,.999f);return 0x80|(3-(int)(s*4))<<4|m.ramp;}
  float k=m.glow>0?1:.62f+.5f*max(0.f,d);auto q=[&](float v){int i=(int)(clampf(v*k,0,1)*15+.5f);return i*17;};return rgbid(q(m.r)<<16|q(m.g)<<8|q(m.b));}
static V O={0,0,0};static float oc=1,os=0,rl=0,osc=1,BI=1,MX=1;
static V M(V p){p=p*osc;p.x*=MX;float c=cosf(rl),s=sinf(rl);V q={p.x*c-p.y*s,p.x*s+p.y*c,p.z};return{O.x+q.x*oc+q.z*os,O.y+q.y,O.z-q.x*os+q.z*oc};}
static void place(V o,float yaw=0,float sc=1){O=o;oc=cosf(yaw);os=sinf(yaw);osc=sc;}
static V fnorm(const vector<V>&p){V n=v3(0,0,0);int k=p.size();for(int i=0;i<k;i++){V a=p[i],b=p[(i+1)%k];n.x+=(a.y-b.y)*(a.z+b.z);n.y+=(a.z-b.z)*(a.x+b.x);n.z+=(a.x-b.x)*(a.y+b.y);}return n;}
static void poly(vector<V> p,const Mat&m){for(auto&q:p)q=M(q);V n=fnorm(p);if(dot(n,n)<1e-9f)return;
  while(p.size()>8){vector<V> a(p.begin(),p.begin()+8);cap.push_back({a,BI});capm.push_back(m);p.erase(p.begin()+1,p.begin()+7);}cap.push_back({p,BI});capm.push_back(m);}
static void quad(V a,V b,V c,V d,const Mat&m){poly({a,b,c,d},m);}
static void box(float x0,float x1,float y0,float y1,float z0,float z1,const Mat&m){V a={x0,y0,z0},b={x1,y0,z0},c={x1,y1,z0},d={x0,y1,z0},e={x0,y0,z1},f={x1,y0,z1},g={x1,y1,z1},h={x0,y1,z1};
  quad(a,b,c,d,m);quad(b,f,g,c,m);quad(f,e,h,g,m);quad(e,a,d,h,m);quad(d,c,g,h,m);}
static float BEV=1;   // 0: square corners (traffic)
static void blk(float w0,float z0,float z1,float y0,float w1,float z2,float z3,float y1,const Mat&m,const Mat*top=0,float bev=0){float b=bev*BEV;
  auto ring=[&](float w,float za,float zb_,float y){if(b<=0)return vector<V>{{-w,y,za},{w,y,za},{w,y,zb_},{-w,y,zb_}};return vector<V>{{-w+b,y,za},{w-b,y,za},{w,y,za+b},{w,y,zb_-b},{w-b,y,zb_},{-w+b,y,zb_},{-w,y,zb_-b},{-w,y,za+b}};};
  auto A=ring(w0,z0,z1,y0),B=ring(w1,z2,z3,y1);int n=A.size();for(int i=0;i<n;i++)quad(A[i],A[(i+1)%n],B[(i+1)%n],B[i],m);poly(B,top?*top:m);}
static void pan(float x0,float x1,float y0,float y1,float z,const Mat&m,float dz=0){float o=BI;BI=1.012f*o;poly({{x0,y0,z},{x1,y0,z},{x1,y1,z+dz},{x0,y1,z+dz}},m);BI=o;}
static void cyl(float r0,float y0,float r1,float y1,int n,const Mat&m,bool capd=true,float ex=1){vector<V> t;for(int i=0;i<n;i++){float a=6.2832f*i/n,b=6.2832f*((i+1)%n)/n;
  if(r1>0)quad({r0*cosf(a),y0,r0*ex*sinf(a)},{r0*cosf(b),y0,r0*ex*sinf(b)},{r1*cosf(b),y1,r1*ex*sinf(b)},{r1*cosf(a),y1,r1*ex*sinf(a)},m);else poly({{r0*cosf(a),y0,r0*ex*sinf(a)},{r0*cosf(b),y0,r0*ex*sinf(b)},{0,y1,0}},m);t.push_back({r1*cosf(a),y1,r1*ex*sinf(a)});}if(capd&&r1>0)poly(t,m);}
static void at(float x,float y,float z,function<void()> f){V o=O;O=M(v3(x,y,z));f();O=o;}
static float sink=0;
static void blob(float r,float h,int n,int k,const Mat&m,float rough=0,unsigned seed=1){(void)rough;(void)seed;auto P=[&](int i,int j){float t=3.1416f*j/k,R=sinf(t)*r,y=(1-cosf(t))*.5f*h,a=6.2832f*((i%n)+.5f)/n;return v3(R*cosf(a),max(y-sink,0.f),R*sinf(a));};
  for(int j=0;j<k;j++)for(int i=0;i<n;i++){if(j==0)poly({P(i,0),P(i,1),P(i+1,1)},m);else if(j==k-1)poly({P(i,j),P(i+1,j),P(i,k)},m);else quad(P(i,j),P(i+1,j),P(i+1,j+1),P(i,j+1),m);}}
