// vehicles.  every material is a ramp of exact sprite-palette colours, so the game can repaint the hero by changing 3 entries
#pragma once
#include "r3d.h"
// paint numbers; the renderer owns four shades of each, and swaps some for traffic colours, brake lights and the player's paint
static Mat BLACK=RAMP(0),DARKM=RAMP(1),GLASS=RAMP(2),REDL=RAMP(3),REDON=RAMP(4),GREY=RAMP(5),LIGHTG=RAMP(6),CREAM=RAMP(7),YEL=RAMP(8),BLU=RAMP(9),BODY=RAMP(10),BODYT=RAMP(10),WHT=RAMP(11),SHAD=RAMP(12),CHR=RAMP(13),RIM=RAMP(14);
static bool SHDW=true;
static void shadow(float w,float z0,float z1){if(!SHDW)return;float o=BI;BI=.985f;quad({-w,.03f,z0},{w,.03f,z0},{w,.03f,z1},{-w,.03f,z1},SHAD);BI=o;}
static int WN=8;static bool RIMS=true;static void wheel(float x,float z,float r,float w){vector<V> a,b,c,d;int n=WN;for(int i=0;i<n;i++){float t=6.2832f*(i+.5f)/n;a.push_back({x-w,r+r*sinf(t),z+r*cosf(t)});b.push_back({x+w,r+r*sinf(t),z+r*cosf(t)});c.push_back({x-w,r+r*.62f*sinf(t),z+r*.62f*cosf(t)});d.push_back({x+w,r+r*.62f*sinf(t),z+r*.62f*cosf(t)});}
  for(int i=0;i<n;i++)quad(a[i],b[i],b[(i+1)%n],a[(i+1)%n],DARKM);if(x<=0)poly(a,BLACK);if(x>=0)poly(b,BLACK);if(RIMS){BI=1.01f;if(x<=0)poly(c,RIM);if(x>=0)poly(d,RIM);BI=1;}}
static void wheels(float x,float zr,float zf,float r,float w){for(int i=-1;i<=1;i+=2){wheel(i*x,zr,r,w);wheel(i*x,zf,r,w*.85f);}}
// Tern: rounded rally coupe, cream roof, full-width light bar, ducktail
static void tern(int brake){Mat L=brake?REDON:REDL;shadow(1.04f,-2.0f,1.9f);wheels(.84f,-1.25f,1.25f,.35f,.18f);
  blk(.95f,-1.88f,1.95f,.26f,1.0f,-1.96f,1.92f,.46f,DARKM,0,.18f);blk(1.0f,-1.96f,1.92f,.46f,1.03f,-1.97f,1.85f,.70f,BODY,0,.2f);
  blk(1.03f,-1.97f,1.85f,.70f,.95f,-1.88f,1.7f,.86f,BODY,0,.22f);blk(.95f,-1.88f,1.7f,.86f,.80f,-1.70f,1.5f,.95f,BODY,&BODYT,.22f);
  for(int i=-1;i<=1;i+=2)at(i*.86f,0,-1.25f,[&]{blk(.19f,-.5f,.5f,.55f,.13f,-.36f,.36f,.84f,BODY,&BODYT,.08f);});
  blk(.80f,-1.55f,.95f,.93f,.60f,-.72f,.22f,1.33f,GLASS,0,.14f);blk(.62f,-.80f,.28f,1.31f,.54f,-.66f,.14f,1.41f,CREAM,0,.14f);
  for(int i=-1;i<=1;i+=2){quad({i*.79f,.95f,-1.5f},{i*.71f,.95f,-1.52f},{i*.53f,1.33f,-.76f},{i*.60f,1.33f,-.72f},BODY);}
  BI=1.02f;blk(.88f,-2.0f,-1.62f,1.0f,.86f,-2.06f,-1.70f,1.12f,CREAM,0,.05f);BI=1;for(int i=-1;i<=1;i+=2)at(i*.6f,0,0,[&]{box(-.05f,.05f,.86f,1.03f,-1.86f,-1.74f,DARKM);});
  pan(-.90f,.90f,.60f,.80f,-1.98f,BLACK);BI=1.004f;pan(-.88f,-.30f,.62f,.78f,-1.99f,L);pan(.30f,.88f,.62f,.78f,-1.99f,L);BI=1.006f;pan(-.88f,-.72f,.66f,.74f,-2.0f,brake?WHT:YEL);pan(.72f,.88f,.66f,.74f,-2.0f,brake?WHT:YEL);BI=1.002f;
  pan(-.25f,.25f,.60f,.78f,-1.99f,WHT);BI=1.005f;pan(-.19f,.19f,.66f,.72f,-2.0f,DARKM);BI=1;
  pan(-.7f,.7f,.28f,.42f,-1.95f,BLACK);for(int i=-1;i<=1;i+=2)pan(i*.45f-.12f,i*.45f+.12f,.27f,.40f,-1.99f,CHR);
  for(int i=-1;i<=1;i+=2)at(i*.98f,.98f,.55f,[&]{box(-.10f,.10f,-.06f,.07f,-.05f,.08f,BODY);});}
// Skua: long wide grand tourer, fastback, tall narrow lamps
static void skua(int brake){Mat L=brake?REDON:REDL;shadow(1.12f,-2.15f,2.1f);wheels(.90f,-1.35f,1.4f,.37f,.21f);
  blk(1.0f,-2.02f,2.1f,.22f,1.06f,-2.10f,2.05f,.42f,DARKM,0,.2f);blk(1.06f,-2.10f,2.05f,.42f,1.09f,-2.12f,1.95f,.66f,BODY,0,.25f);blk(1.09f,-2.12f,1.95f,.66f,.98f,-2.02f,1.75f,.84f,BODY,0,.25f);blk(.98f,-2.02f,1.75f,.84f,.82f,-1.86f,1.5f,.91f,BODY,&BODYT,.25f);
  for(int i=-1;i<=1;i+=2)at(i*.90f,0,-1.35f,[&]{blk(.22f,-.55f,.55f,.5f,.14f,-.4f,.4f,.86f,BODY,&BODYT,.1f);});
  blk(.78f,-1.82f,.7f,.89f,.52f,-.66f,.1f,1.25f,GLASS,0,.12f);blk(.54f,-.75f,.16f,1.23f,.46f,-.6f,.02f,1.31f,BODY,&BODYT,.12f);
  for(int i=-1;i<=1;i+=2)quad({i*.80f,.90f,-1.8f},{i*.62f,.90f,-1.84f},{i*.44f,1.26f,-.72f},{i*.54f,1.26f,-.68f},BODY);
  for(int k=0;k<3;k++){float t=.2f+k*.24f;quad({-.6f+t*.2f,.9f+t*.36f,-1.84f+t*1.16f},{.6f-t*.2f,.9f+t*.36f,-1.84f+t*1.16f},{.59f-t*.2f,.95f+t*.36f,-1.72f+t*1.16f},{-.59f+t*.2f,.95f+t*.36f,-1.72f+t*1.16f},DARKM);}
  pan(-1.0f,1.0f,.40f,.52f,-2.12f,DARKM);for(int i=-1;i<=1;i+=2){float a=i*.86f;pan(a-.14f,a+.14f,.54f,.82f,-2.12f,BLACK);BI=1.004f;pan(a-.11f,a+.11f,.56f,.80f,-2.13f,L);BI=1;pan(i*.5f-.17f,i*.5f+.17f,.25f,.37f,-2.12f,CHR);}
  pan(-.62f,.62f,.62f,.70f,-2.12f,BLACK);BI=1.004f;pan(-.26f,.26f,.55f,.72f,-2.13f,WHT);BI=1.006f;pan(-.20f,.20f,.61f,.67f,-2.14f,DARKM);BI=1;pan(-.95f,.95f,.20f,.28f,-2.08f,BLACK);
  BI=1.02f;blk(.80f,-2.06f,-1.9f,.86f,.78f,-2.12f,-1.96f,.95f,BODYT,0,.03f);BI=1;}
// Plover: tall short hatch, roof rack, round lamps set high
static void plover(int brake){Mat L=brake?REDON:REDL;shadow(.98f,-1.6f,1.6f);wheels(.80f,-1.05f,1.05f,.35f,.17f);
  blk(.90f,-1.52f,1.55f,.28f,.94f,-1.58f,1.55f,.46f,DARKM,0,.18f);blk(.94f,-1.58f,1.55f,.46f,.96f,-1.58f,1.5f,.80f,BODY,0,.2f);blk(.96f,-1.58f,1.5f,.80f,.88f,-1.5f,1.4f,.90f,BODY,&BODYT,.2f);
  for(int i=-1;i<=1;i+=2)at(i*.80f,0,-1.05f,[&]{blk(.19f,-.46f,.46f,.55f,.15f,-.34f,.34f,.82f,DARKM,0,.08f);});
  blk(.87f,-1.5f,.9f,.88f,.74f,-1.3f,.4f,1.40f,GLASS,0,.14f);blk(.76f,-1.36f,.46f,1.37f,.68f,-1.22f,.32f,1.48f,CREAM,0,.14f);
  for(int i=-1;i<=1;i+=2)quad({i*.87f,.9f,-1.42f},{i*.74f,.9f,-1.5f},{i*.64f,1.4f,-1.32f},{i*.74f,1.4f,-1.26f},BODY);
  BI=1.02f;for(int i=-1;i<=1;i+=2)box(i*.55f-.03f,i*.55f+.03f,1.48f,1.58f,-1.1f,.2f,DARKM);for(int k=0;k<3;k++)box(-.6f,.6f,1.55f,1.60f,-1.05f+k*.5f,-.98f+k*.5f,GREY);at(-.2f,1.58f,-.6f,[&]{box(-.28f,.3f,0,.18f,-.3f,.35f,YEL);});BI=1;
  for(int i=-1;i<=1;i+=2){vector<V> p,q;for(int k=0;k<12;k++){float t=.5236f*k;p.push_back({i*.74f+.15f*cosf(t),.72f+.15f*sinf(t),-1.60f});q.push_back({i*.74f+.06f*cosf(t),.72f+.06f*sinf(t),-1.62f});}BI=1.01f;poly(p,L);BI=1.02f;poly(q,brake?WHT:YEL);BI=1;}
  pan(-.44f,.44f,.62f,.68f,-1.59f,BLACK);pan(-.25f,.25f,.70f,.84f,-1.59f,WHT);BI=1.005f;pan(-.19f,.19f,.74f,.79f,-1.6f,DARKM);BI=1;pan(-.88f,.88f,.30f,.44f,-1.58f,GREY);pan(.3f,.52f,.26f,.36f,-1.61f,CHR);}
static void hero(int m,int brake){if(m==0)tern(brake);else if(m==1)skua(brake);else plover(brake);}
// ---- traffic
static void hatch(){shadow(1.0f,-1.75f,1.7f);wheels(.78f,-1.1f,1.1f,.33f,.16f);blk(.88f,-1.66f,1.7f,.26f,.91f,-1.72f,1.7f,.42f,DARKM,0,.15f);blk(.91f,-1.72f,1.7f,.42f,.93f,-1.72f,1.6f,.74f,YEL,0,.18f);blk(.93f,-1.72f,1.6f,.74f,.84f,-1.6f,1.4f,.88f,YEL,0,.18f);
  blk(.83f,-1.62f,.9f,.87f,.66f,-1.3f,.25f,1.36f,GLASS,0,.12f);blk(.68f,-1.38f,.3f,1.34f,.6f,-1.24f,.18f,1.44f,YEL,0,.12f);for(int i=-1;i<=1;i+=2){quad({i*.83f,.88f,-1.5f},{i*.70f,.88f,-1.62f},{i*.57f,1.36f,-1.32f},{i*.66f,1.36f,-1.24f},YEL);pan(i*.78f-.12f,i*.78f+.12f,.56f,.86f,-1.73f,REDL);}
  pan(-.27f,.27f,.52f,.66f,-1.73f,WHT);BI=1.005f;pan(-.2f,.2f,.56f,.62f,-1.74f,DARKM);BI=1;pan(-.86f,.86f,.28f,.40f,-1.72f,GREY);}
static void van(){shadow(1.1f,-2.25f,2.2f);wheels(.88f,-1.4f,1.45f,.37f,.18f);blk(1.0f,-2.2f,2.2f,.3f,1.02f,-2.24f,2.2f,.5f,DARKM,0,.14f);blk(1.02f,-2.24f,2.2f,.5f,1.02f,-2.24f,2.1f,1.05f,BLU,0,.16f);blk(1.02f,-2.24f,1.9f,1.05f,.92f,-2.14f,1.3f,1.78f,WHT,0,.16f);
  for(int i=-1;i<=1;i+=2){float a=i*.42f;pan(a-.35f,a+.35f,1.16f,1.58f,-2.2f,GLASS,.06f);pan(i*.92f-.09f,i*.92f+.09f,.62f,1.02f,-2.25f,REDL);}pan(-.02f,.02f,.55f,1.7f,-2.23f,DARKM,.08f);pan(-.27f,.27f,.6f,.76f,-2.25f,WHT);pan(-1,1,.34f,.48f,-2.24f,GREY);BI=1.02f;box(-.6f,.6f,1.78f,1.84f,-1.6f,.6f,GREY);BI=1;}
static void truck(){shadow(1.2f,-2.95f,2.6f);wheels(.94f,-1.9f,1.8f,.46f,.22f);box(-1.0f,1.0f,.46f,.66f,-2.7f,2.3f,DARKM);blk(1.12f,-2.8f,1.0f,.66f,1.12f,-2.8f,1.0f,2.85f,LIGHTG);blk(1.0f,1.1f,2.55f,.5f,.88f,1.2f,2.35f,2.2f,YEL,0,.12f);
  pan(-1.08f,1.08f,1.45f,1.95f,-2.81f,BLU);BI=1.004f;pan(-1.08f,1.08f,1.62f,1.76f,-2.82f,WHT);BI=1;for(int s=-1;s<=1;s+=2)quad({s*1.13f,1.45f,-2.8f},{s*1.13f,1.45f,1.0f},{s*1.13f,1.95f,1.0f},{s*1.13f,1.95f,-2.8f},BLU);
  pan(-.03f,.03f,.7f,2.8f,-2.82f,DARKM);for(int i=-1;i<=1;i+=2){pan(i*.55f-.03f,i*.55f+.03f,.8f,2.7f,-2.82f,GREY);pan(i*.92f-.15f,i*.92f+.15f,.48f,.64f,-2.82f,REDL);pan(i*.7f-.2f,i*.7f+.2f,.12f,.44f,-2.6f,BLACK);}pan(-.27f,.27f,.40f,.55f,-2.83f,WHT);}
static void bus(){shadow(1.24f,-3.3f,3.3f);wheels(.98f,-2.0f,2.2f,.46f,.2f);blk(1.16f,-3.1f,3.3f,.34f,1.18f,-3.12f,3.3f,.6f,DARKM,0,.18f);blk(1.18f,-3.12f,3.3f,.6f,1.18f,-3.12f,3.3f,1.4f,REDL,0,.18f);blk(1.18f,-3.12f,3.3f,1.4f,1.12f,-3.06f,3.2f,2.3f,GLASS,0,.18f);blk(1.14f,-3.1f,3.25f,2.3f,1.0f,-2.95f,3.1f,2.7f,CREAM,0,.18f);
  pan(-.98f,.98f,1.34f,1.46f,-3.13f,CREAM);for(int i=-1;i<=1;i+=2){pan(i*1.05f-.1f,i*1.05f+.1f,1.4f,2.32f,-3.12f,CREAM);pan(i*.98f-.14f,i*.98f+.14f,.72f,1.2f,-3.14f,REDON);}pan(-.6f,.6f,.68f,1.18f,-3.13f,DARKM);for(int k=0;k<3;k++){BI=1.004f;pan(-.55f,.55f,.74f+k*.15f,.80f+k*.15f,-3.14f,GREY);BI=1;}pan(-.55f,.55f,2.36f,2.58f,-3.1f,BLACK,.06f);BI=1.004f;pan(-.48f,.48f,2.42f,2.52f,-3.12f,YEL,.04f);BI=1;pan(-.27f,.27f,.44f,.58f,-3.14f,WHT);}
static void bike(){shadow(.42f,-1.0f,.9f);wheel(0,-.7f,.34f,.13f);wheel(0,.75f,.33f,.1f);blk(.19f,-1.0f,.6f,.52f,.24f,-.95f,.5f,.88f,REDL,0,.06f);pan(-.15f,.15f,.70f,.82f,-1.0f,REDON);pan(-.11f,.11f,.48f,.62f,-1.0f,WHT);
  blk(.24f,-.36f,.1f,.82f,.36f,-.24f,.2f,1.38f,GREY,0,.1f);for(int i=-1;i<=1;i+=2)at(i*.34f,0,0,[&]{blk(.10f,-.34f,.2f,.40f,.13f,-.3f,.25f,.9f,DARKM,0,.04f);blk(.09f,-.1f,.6f,.92f,.1f,-.15f,.2f,1.3f,GREY,0,.04f);});
  at(0,1.36f,-.02f,[&]{blob(.2f,.38f,10,6,WHT);});BI=1.02f;at(0,1.46f,-.2f,[&]{pan(-.15f,.15f,0,.08f,-.02f,REDL);});BI=1;}
// Marlow: low violet wedge, twin-post wing, four round lamps (uses the blue ramp)
static void rival(){shadow(1.1f,-2.05f,2.0f);wheels(.9f,-1.25f,1.3f,.36f,.21f);blk(1.0f,-1.96f,2.0f,.2f,1.05f,-2.02f,1.95f,.40f,DARKM,0,.16f);blk(1.05f,-2.02f,1.95f,.40f,1.08f,-2.03f,1.7f,.68f,BLU,0,.2f);blk(1.08f,-2.03f,1.7f,.68f,.92f,-1.9f,1.3f,.86f,BLU,0,.2f);
  blk(.76f,-1.6f,.8f,.85f,.52f,-.75f,.1f,1.18f,GLASS,0,.12f);blk(.54f,-.82f,.14f,1.17f,.46f,-.68f,0,1.24f,BLU,0,.1f);pan(-.95f,.95f,.42f,.64f,-2.04f,BLACK);
  for(int i=0;i<4;i++){float x=(i<2?-.78f+i*.32f:.46f+(i-2)*.32f);vector<V> p;for(int k=0;k<10;k++)p.push_back({x+.12f*cosf(.6283f*k),.53f+.12f*sinf(.6283f*k),-2.06f});BI=1.012f;poly(p,REDL);BI=1;}
  pan(-.25f,.25f,.44f,.58f,-2.06f,WHT);for(int i=-1;i<=1;i+=2)at(i*.62f,0,0,[&]{box(-.06f,.06f,.84f,1.22f,-1.95f,-1.78f,DARKM);pan(-.12f,.12f,.24f,.34f,-2.02f,CHR);});BI=1.02f;blk(1.06f,-2.12f,-1.7f,1.2f,1.06f,-2.14f,-1.74f,1.29f,YEL);BI=1;}
