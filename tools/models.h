// roadside models for the terrain stream: few, large, two-tone faces, so they read well at 320x224 and pack small.  metres, base at y=0, seen from -z
#pragma once
#include "r3d.h"
static Mat T2(int light,int dark){static vector<pair<int,int>> k;for(size_t i=0;i<k.size();i++)if(k[i]==make_pair(light,dark))return RAMP(1000+i);k.push_back({light,dark});tones.push_back({dark,light});return RAMP(999+k.size());}
static Mat F1(int c){return T2(c,c);}
static void palm(int v){float b=1.5f+.4f*v,h=6.2f+.5f*v;Mat T=T2(0xb47848,0x6c4824);V p={0,-.5f,0};for(int i=0;i<3;i++){float t=(i+1)/3.f;V c={b*t*t,h*t,0};float r0=.27f-.04f*i,r1=.23f-.04f*i;V A[4]={{-r0,0,0},{0,0,-r0},{r0,0,0},{0,0,r0}},B[4]={{-r1,0,0},{0,0,-r1},{r1,0,0},{0,0,r1}};for(int k=0;k<4;k++)quad(p+A[k],p+A[(k+1)%4],c+B[(k+1)%4],c+B[k],T);p=c;}
  Mat L=F1(0x48b424),D=F1(0x246c24);for(int i=0;i<7;i++){float a=.8976f*i+.35f+.4f*v,L_=2.7f,x=cosf(a),z=sinf(a);V s={-z*.42f,-.1f,x*.42f},m=p+v3(x*L_*.55f,.55f,z*L_*.55f),e=p+v3(x*L_,-.75f,z*L_);const Mat&q=i&1?D:L;quad(p,m+s,e,m-s,q);}}
static void pine(int v,bool snow){float s=1+.18f*v;cyl(.26f*s,-.5f,.2f*s,1.7f*s,4,F1(0x6c4824));Mat g=snow?T2(0xfcfcfc,0x48909c):T2(0x2c9048,0x185c3c);for(int k=0;k<3;k++){float y=(1.2f+k*1.9f)*s,r=(2.3f-k*.6f)*s;BI=1+.004f*k;cyl(r,y,0,y+3.1f*s,6,g,false);}BI=1;}
static void roundtree(int v){cyl(.24f,-.5f,.2f,1.9f,4,F1(0x5c3c28));at(0,1.4f,0,[&]{blob(1.9f,3.0f,7,4,v?T2(0xfcb424,0xd86c00):T2(0xe87818,0xa83c10));});at(v?-1.0f:1.0f,1.3f,-.6f,[&]{blob(1.1f,1.9f,6,3,v?T2(0xe87818,0xa83c10):T2(0xfcb424,0xd86c00));});}
static void house(int v){Mat W_=T2(0xfcfcfc,0xb4b4d8),B=F1(0x2448b4),R=T2(0xd86c48,0x904824);float w=3.6f+v*.6f,h=3.6f+(v%2)*1.6f;box(-w,w,-.5f,h,-3,4,W_);
  if(v==0){box(-w*.55f,w*.35f,h,h+2.0f,-1.2f,3,W_);at(-w*.1f,h+2.0f,.9f,[&]{cyl(1.6f,0,1.1f,1.0f,8,B);cyl(1.1f,1.0f,.1f,1.6f,8,B);});}
  else{V a={-w-.3f,h,-3.3f},b={w+.3f,h,-3.3f},c={w-.6f,h+1.7f,.5f},d={-w+.6f,h+1.7f,.5f};quad(a,b,c,d,R);poly({a,d,{-w-.3f,h,4.3f}},R);poly({b,c,{w+.3f,h,4.3f}},R);}
  BI=1.01f;pan(-.7f,.7f,0,2.5f,-3.02f,B);for(int i=-1;i<=1;i+=2){float x=i*w*.62f;pan(x-.55f,x+.55f,1.3f,2.6f,-3.02f,B);float sx=i*(w+.01f);quad({sx,1.3f,-.8f},{sx,1.3f,.8f},{sx,2.6f,.8f},{sx,2.6f,-.8f},B);}BI=1;}
static void hut(int v){int cc[2]={0xd82424,0x2490b4};Mat A=F1(cc[v&1]),W_=F1(0xfcfcfc),D=F1(0x6c4824);box(-1.8f,1.8f,-.5f,2.6f,-1.6f,1.6f,W_);BI=1.01f;pan(-1.8f,1.8f,0,.95f,-1.62f,A);pan(-1.3f,1.3f,1.1f,2.2f,-1.63f,D);BI=1;for(int s=-1;s<=1;s+=2)quad({s*1.81f,-.5f,-1.6f},{s*1.81f,-.5f,1.6f},{s*1.81f,.95f,1.6f},{s*1.81f,.95f,-1.6f},A);
  for(int i=0;i<5;i++){float x0=-2.3f+i*.92f,x1=x0+.92f;quad({x0,2.4f,-2.3f},{x1,2.4f,-2.3f},{x1*.85f,3.9f,0},{x0*.85f,3.9f,0},i&1?W_:A);}for(int s=-1;s<=1;s+=2)poly({{s*2.3f,2.4f,-2.3f},{s*1.95f,3.9f,0},{s*2.3f,2.4f,2.2f}},A);}
static void turbine(int v){Mat W_=T2(0xfcfcfc,0xb4b4d8);cyl(.6f,-1,.3f,15,5,W_);box(-.45f,.45f,14.6f,15.6f,-.6f,1.6f,W_);BI=1.01f;at(0,15.1f,-.8f,[&]{for(int i=0;i<3;i++){float a=.5f+v*.7f+2.0944f*i,c=cosf(a),d=sinf(a);quad({-.4f*d,.4f*c,0},{.65f*d+1.5f*c,-.65f*c+1.5f*d,0},{7.6f*c,7.6f*d,0},{-.3f*d+1.5f*c,.3f*c+1.5f*d,0},F1(0xfcfcfc));}});BI=1;}
static void cactus(int v){Mat G=T2(0x48b448,0x246c24);auto limb=[&](float x,float y0,float y1,float r){at(x,0,0,[&]{cyl(r,y0,r*.8f,y1,5,G);});};limb(0,-.5f,4.3f+v*.5f,.45f);box(-1.5f,-.3f,1.5f,2.05f,-.22f,.22f,G);limb(-1.3f,1.5f,3.3f,.3f);box(.3f,1.4f,2.1f,2.6f,-.2f,.2f,G);limb(1.15f,2.1f,3.9f,.28f);}
static void rock(int v,int c1,int c2){Mat m=T2(c1,c2);cyl(1.9f+v*.3f,-.5f,1.1f,1.7f+v*.6f,6,m);at(1.8f,0,-.7f,[&]{cyl(1.0f,-.5f,.55f,1.1f,5,m);});}
static void spire(int v){float w=3.4f+v,h=11+v*3;Mat a=T2(0xf0783c,0xb44824),b=T2(0xd85424,0x902400);float r=w,y=-1;float q[5]={1,.78f,.9f,.6f,.7f};for(int k=0;k<4;k++){float r1=w*q[k+1],y1=h*(k+1)/4.f;cyl(r,y,r1,y1,6,k&1?b:a);r=r1;y=y1;}}
static void lamp(int c,int glow){Mat P=F1(c);box(-.1f,.1f,-1,5.7f,-.1f,.1f,P);box(0,1.7f,5.55f,5.75f,-.09f,.09f,P);BI=1.01f;box(1.0f,1.8f,5.25f,5.55f,-.25f,.25f,F1(glow));BI=1;}
static void lantern(int v){Mat R=T2(0xd83c24,0x902424);for(int i=-1;i<=1;i+=2)box(i*1.2f-.12f,i*1.2f+.12f,-.5f,6,-.12f,.12f,R);box(-1.6f,1.6f,5.3f,5.55f,-.14f,.14f,R);box(-2.0f,2.0f,5.9f,6.2f,-.2f,.2f,R);BI=1.02f;for(int i=0;i<2;i++)at(-.62f+i*1.24f,3.7f,-.1f,[&]{Mat m=i==(v&1)?T2(0xfcd848,0xfc9000):T2(0xfc9000,0xd86c24);cyl(.3f,0,.55f,.65f,6,m);cyl(.55f,.65f,.3f,1.3f,6,m);});BI=1;}
// city blocks stand at an angle to the road, so two faces always show; tiers step back towards the top.  v 0-2: beside the road, 3-5: the rows behind
static void turn(float a){oc=cosf(a);os=sinf(a);}
static float RK=0; // steps ahead of the camera
static void bands(float w,float d,float y0,float y1,float step,unsigned seed,int lit,int dim){if(RK>42)return; // window bands on the two faces that can be seen from either side of the road
  int r=0;for(float y=y0;y+step*.5f<y1;y+=step,r++){unsigned x=(r*37+seed*777)*2654435761u;Mat L=F1(lit),D=F1(dim);float g=step*.42f;
    for(int q=0;q<2;q++){float a=q?.12f:-.86f,b=q?.86f:-.12f;if((x>>(28+q))&1||((x>>(26+q))&1))pan(a*w,b*w,y,y+g,-d-.02f,L);
      for(int s=-1;s<=1;s+=2)if((x>>(24+q))&1||((x>>(22+q))&1))quad({s*(w+.02f),y,a*d},{s*(w+.02f),y,b*d},{s*(w+.02f),y+g,b*d},{s*(w+.02f),y+g,a*d},D);}}}
static void tower_city(int v){static const float an[6]={.62f,-.7f,.55f,-.5f,.72f,-.62f},ht[6]={11,16,21,15,20,26};static const int c[6][2]={{0x6c4890,0x301860},{0x4860a8,0x182460},{0x904878,0x481848},{0x483c78,0x24246c},{0x483c78,0x24246c},{0x6c4890,0x301860}};
  turn(an[v]);float h=ht[v],w=v<3?4.2f:5.4f;Mat B=T2(c[v][0],c[v][1]);int lit=v%3==1?0x6cd8fc:0xfcd848,dim=v%3==1?0x2490d8:0xd89024;
  if(v<3)box(-w-.9f,w+.9f,-1,2.4f,-w-.9f,w+.9f,T2(0xb490b4,0x6c4878));
  box(-w,w,-1,h*.7f,-w,w,B);box(-w*.68f,w*.68f,h*.7f,h,-w*.68f,w*.68f,B);BI=1.004f;bands(w,w,v<3?3.4f:2.5f,h*.7f-.6f,v<3?3.6f:6.f,v+3,lit,dim);if(v<3)bands(w*.68f,w*.68f,h*.7f+.8f,h-.4f,3.6f,v+9,lit,dim);BI=1;
  if(v==1){BI=1.03f;box(-w-.25f,-w+1.5f,h*.18f,h*.66f,-w-.5f,-w-.1f,T2(0xfc24b4,0xb41890));BI=1;}
  box(-w*.25f,w*.25f,h,h+1.3f,-w*.25f,w*.25f,B);box(-.12f,.12f,h+1.3f,h+4,-.12f,.12f,F1(0xfc4824));}
static void watchtower(int v){Mat T=T2(0x906c3c,0x6c4824);for(int i=-1;i<=1;i+=2)for(int k=-1;k<=1;k+=2)quad({i*1.8f,-.5f,k*1.7f},{i*1.4f,-.5f,k*1.7f},{i*.9f,6.4f,k*1.1f},{i*1.25f,6.4f,k*1.1f},T);for(int k=0;k<2;k++)box(-1.5f+k*.25f,1.5f-k*.25f,2+k*2.2f,2.3f+k*2.2f,-1.5f,-1.35f,T);box(-1.7f,1.7f,6.3f,8.7f,-1.6f,1.6f,T);BI=1.01f;pan(-1.0f,1.0f,7.2f,8.3f,-1.62f,F1(0x241818));BI=1;cyl(2.9f,8.6f,0,10.4f,4,T2(0xd83c24,0x902424),false);}
static void lighthouse(){Mat R=T2(0xd82424,0x902424),W_=T2(0xfcfcfc,0xb4b4d8);for(int k=0;k<5;k++){float r0=1.9f-k*.18f;cyl(r0,k*2.04f-(k?0:.5f),r0-.18f,(k+1)*2.04f,8,k&1?R:W_,false);}cyl(1.35f,10.2f,1.35f,10.5f,8,F1(0x484848));cyl(.75f,10.5f,.75f,11.8f,6,F1(0xfcd848));cyl(1.1f,11.8f,.1f,12.9f,8,R);}
static void boat(int v){Mat W_=F1(0xfcfcfc),S=F1(0xd82424);quad({-3,-.3f,-.4f},{2.4f,-.3f,-.4f},{3.6f,1.1f,-.8f},{-3.2f,1.1f,-.8f},F1(0x2448b4));poly({{.15f,1.5f,0},{3.0f,1.5f,0},{.15f,8.8f,0}},W_);poly({{-.15f,1.5f,0},{-2.7f,1.5f,0},{-.15f,8.0f,0}},S);}
static void crystal(int v){auto c=[&](float x,float z,float r,float h,float lean,Mat a){at(x,0,z,[&]{for(int i=0;i<5;i++){float t=1.2566f*i+.2f,u=t+1.2566f;V b0={r*cosf(t),-.5f,r*sinf(t)},b1={r*cosf(u),-.5f,r*sinf(u)},m0={r*1.15f*cosf(t)+lean*.6f,h*.68f,r*1.15f*sinf(t)},m1={r*1.15f*cosf(u)+lean*.6f,h*.68f,r*1.15f*sinf(u)},tp={lean,h,0};quad(b0,b1,m1,m0,a);poly({m0,m1,tp},a);}});};
  Mat A=T2(0xb4fcfc,0x2490d8),B=T2(0xd890fc,0x6c48b4);c(0,0,.8f,5.0f+v*.7f,.3f,A);c(1.3f,-.4f,.55f,3.1f,.8f,B);c(-1.2f,-.3f,.6f,3.7f,-.7f,v?B:A);}
static void blk0(float x,float w0,float d0,float y0,float w1,float d1,float y1,const Mat&m){at(x,0,0,[&]{blk(w0,-d0,d0,y0,w1,-d1,d1,y1,m);});}
static void pylon(){ // suspension bridge tower: two legs beside the road, joined above it.  the cables belong to the road (scene.cpp)
  Mat A=T2(0xb4b4d8,0x6c6c9c);for(int s=-1;s<=1;s+=2)blk0(s*7.1f,.62f,.8f,-3,.45f,.6f,17,A);
  box(-6.6f,6.6f,8.0f,9.3f,-.5f,.5f,A);box(-6.7f,6.7f,14.6f,15.7f,-.5f,.5f,A);BI=1.01f;for(int s=-1;s<=1;s+=2)box(s*7.1f-.3f,s*7.1f+.3f,17,17.7f,-.3f,.3f,F1(0xfc4824));BI=1;}
static void chevron(int){Mat R=F1(0xd82424),W_=F1(0xfcfcfc),P=F1(0x6c6c6c);for(int i=-1;i<=1;i+=2)box(i*.85f-.08f,i*.85f+.08f,-.3f,.7f,.02f,.1f,P);box(-1.3f,1.3f,.6f,2.3f,0,.12f,R);BI=1.02f;for(int i=0;i<2;i++){float x=-1.0f+i*1.0f;quad({x,.72f,-.02f},{x+.5f,.72f,-.02f},{x+.98f,1.45f,-.02f},{x+.48f,1.45f,-.02f},W_);quad({x+.48f,1.45f,-.02f},{x+.98f,1.45f,-.02f},{x+.5f,2.18f,-.02f},{x,2.18f,-.02f},W_);}BI=1;}
static void sign_fork(){Mat G=F1(0x186c48),W_=F1(0xfcfcfc),P=F1(0x6c6c6c);for(int i=-1;i<=1;i+=2)box(i*1.3f-.09f,i*1.3f+.09f,-.3f,1.4f,.05f,.14f,P);box(-2.9f,2.9f,1.2f,3.9f,0,.15f,W_);for(int i=-1;i<=1;i+=2){float o=i*1.45f;BI=1.01f;pan(o-1.3f,o+1.3f,1.35f,3.75f,-.02f,G);BI=1.05f;poly({{o+i*1.05f,2.55f,-.04f},{o+i*.05f,3.5f,-.04f},{o+i*.05f,1.6f,-.04f}},W_);quad({o+i*.12f,2.25f,-.04f},{o-i*.95f,2.25f,-.04f},{o-i*.95f,2.85f,-.04f},{o+i*.12f,2.85f,-.04f},W_);BI=1;}}
static void gpost(){Mat A=T2(0xfcfcfc,0xb4b4d8),R=T2(0xd82424,0x902424);for(int k=0;k<5;k++)box(-.32f,.32f,k*1.4f-(k?0:.5f),k*1.4f+1.4f,-.32f,.32f,k&1?R:A);}
static void gbanner(int finish){Mat W_=F1(0xfcfcfc),K=F1(finish?0x241818:0xd82424);for(int r=0;r<2;r++)for(int i=0;i<3;i++)pan(-1.55f+i*1.034f,-.516f+i*1.034f,4.9f+r*.95f,5.85f+r*.95f,0,(i+r)&1?K:W_);}
static void portal(int,int,int){}
static void billboard(int v){int bg[3]={0xfcb424,0x2490b4,0xd8246c};for(int i=-1;i<=1;i+=2)box(i*1.9f-.14f,i*1.9f+.14f,-.3f,1.7f,.02f,.2f,F1(0x6c4824));Mat W_=F1(0xfcfcfc);box(-2.9f,2.9f,1.5f,4.6f,0,.2f,W_);BI=1.01f;pan(-2.6f,2.6f,1.75f,4.35f,-.02f,F1(bg[v%3]));BI=1.05f;
  if(v==0){at(1.1f,2.0f,-.04f,[&]{vector<V> p;for(int i=0;i<8;i++)p.push_back({1.0f*cosf(i*.7854f+.39f),1.05f+1.0f*sinf(i*.7854f+.39f),0});poly(p,F1(0xd82424));});pan(-2.1f,-.5f,2.3f,2.8f,-.04f,W_);pan(-2.1f,-.9f,3.2f,3.7f,-.04f,W_);}
  else if(v==1)for(int k=0;k<2;k++)poly({{-2.3f+k*2.1f,2.0f,-.04f},{0.1f+k*2.1f,2.0f,-.04f},{-1.1f+k*2.1f,3.4f+k*.6f,-.04f}},W_);
  else{pan(-2.1f,-.2f,2.1f,3.9f,-.04f,W_);for(int k=0;k<2;k++)pan(.4f,2.1f,2.3f+k*.9f,2.7f+k*.9f,-.04f,W_);}BI=1;}
static void bush(int c){Mat m=T2(0x48b424,0x246c24);cyl(1.4f,-.4f,.8f,1.5f,6,m);at(1.2f,0,-.3f,[&]{cyl(.9f,-.4f,.5f,1.0f,5,m);});}
