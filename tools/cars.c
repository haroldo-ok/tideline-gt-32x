// original vehicle models, rendered to indexed sprites.  out: raw frames, 48x40 each
#include "raster.h"
// sprite palette: 0 transparent 1 black 2 white 3 dkgrey 4 ltgrey 5 bodyA light 6 bodyA dark 7 glass 8 red lamp 9 bodyB light 10 bodyB dark 11 bodyC light 12 bodyC dark 13 yellow 14 shadow 15 cream
static float R_[9];static float SZ=1;static float yOff=0,roll=0;
static V X(float x,float y,float z){float c=cosf(roll),s=sinf(roll);float x2=x*c-y*s,y2=x*s+y*c;return v3(x2,y2+yOff,z);}
static float cy_,sy_;static V Y(float x,float y,float z){V a=X(x,y,z);return v3(a.x*cy_+a.z*sy_,a.y,-a.x*sy_+a.z*cy_);}
static float B0=1;
static void f4(V a,V b,V c,V d,int l,int k){V n=norm(cross(sub(b,a),sub(c,a)));V t=sub(a,camp);if(dot(n,t)>0)n=v3(-n.x,-n.y,-n.z);
  float s=n.y*.8f-n.x*.45f-n.z*.25f;V q[4]={a,b,c,d};poly(q,4,s>.12f?l:k,s>.12f?l:k,B0);}
// tapered block: bottom rect (x half w0, z0..z1 at y0) to top rect (w1, z2..z3 at y1)
static void blk(float w0,float z0,float z1,float y0,float w1,float z2,float z3,float y1,int l,int k){
  V a=Y(-w0,y0,z0),b=Y(w0,y0,z0),c=Y(w0,y0,z1),d=Y(-w0,y0,z1),e=Y(-w1,y1,z2),f=Y(w1,y1,z2),g=Y(w1,y1,z3),h=Y(-w1,y1,z3);
  f4(a,b,f,e,l,k);f4(b,c,g,f,l,k);f4(c,d,h,g,l,k);f4(d,a,e,h,l,k);f4(e,f,g,h,l,k);}
static void pan(float x0,float x1,float y0,float y1,float z,int c){V q[4]={Y(x0,y0,z),Y(x1,y0,z),Y(x1,y1,z),Y(x0,y1,z)};poly(q,4,c,c,B0*1.05f);}
static void wheel(float x,float z,float r,float w){V p[10],q[10];for(int i=0;i<10;i++){float a=.6283f*i;p[i]=Y(x-w,r+r*sinf(a),z+r*cosf(a));q[i]=Y(x+w,r+r*sinf(a),z+r*cosf(a));}
  poly(p,10,3,3,B0);poly(q,10,3,3,B0);for(int i=0;i<10;i++){V t[4]={p[i],q[i],q[(i+1)%10],p[(i+1)%10]};poly(t,4,1,1,B0);}}
static void shadow(float w,float z0,float z1){V q[4]={Y(-w,.02f,z0),Y(w,.02f,z0),Y(w,.02f,z1),Y(-w,.02f,z1)};poly(q,4,14,14,.98f);}
// the player's car: a stubby rounded rally coupe with a cream roof and a full-width light bar
static void hero(int brake){roll*=1;shadow(1.02f,-1.9f,1.9f);
  for(int i=-1;i<=1;i+=2){wheel(i*.82f,-1.25f,.34f,.17f);wheel(i*.82f,1.25f,.34f,.15f);}
  blk(.98f,-1.85f,1.95f,.28f,1.0f,-1.95f,1.9f,.62f,5,6); // sills
  blk(1.0f,-1.95f,1.9f,.62f,.84f,-1.75f,1.6f,.92f,5,6);  // shoulders
  blk(.80f,-1.6f,.85f,.92f,.60f,-.75f,.15f,1.36f,7,7);     // glasshouse
  blk(.62f,-.8f,.2f,1.35f,.56f,-.7f,.1f,1.42f,15,4);       // cream roof
  B0=1.02f;blk(.86f,-1.95f,-1.7f,1.06f,.82f,-1.98f,-1.72f,1.13f,15,4);pan(-.62f,-.52f,.9f,1.08f,-1.8f,1);pan(.52f,.62f,.9f,1.08f,-1.8f,1);B0=1; // ducktail
  pan(-.88f,.88f,.60f,.74f,-1.97f,1);pan(-.86f,-.34f,.62f,.72f,-2.0f,brake?13:8);pan(.34f,.86f,.62f,.72f,-2.0f,brake?13:8);
  pan(-.26f,.26f,.40f,.54f,-1.99f,15);pan(-.9f,.9f,.24f,.34f,-1.96f,3);pan(-.55f,-.35f,.24f,.33f,-2.02f,4);pan(.35f,.55f,.24f,.33f,-2.02f,4);
  pan(-.12f,.12f,.92f,.94f,-1.75f,15);}
static void hatch(){int l=9,k=10;shadow(.98f,-1.7f,1.7f);for(int i=-1;i<=1;i+=2){wheel(i*.76f,-1.1f,.32f,.15f);wheel(i*.76f,1.1f,.32f,.15f);}
  blk(.88f,-1.65f,1.7f,.26f,.9f,-1.7f,1.7f,.9f,l,k);blk(.86f,-1.68f,.8f,.9f,.68f,-1.4f,.2f,1.5f,7,7);blk(.7f,-1.42f,.3f,1.5f,.66f,-1.35f,.2f,1.58f,l,k);
  pan(-.86f,-.66f,.62f,.9f,-1.72f,8);pan(.66f,.86f,.62f,.9f,-1.72f,8);pan(-.24f,.24f,.5f,.64f,-1.72f,2);pan(-.88f,.88f,.26f,.4f,-1.72f,3);}
static void van(){int l=11,k=12;shadow(1.08f,-2.2f,2.2f);for(int i=-1;i<=1;i+=2){wheel(i*.86f,-1.4f,.36f,.17f);wheel(i*.86f,1.4f,.36f,.17f);}
  blk(1,-2.2f,2.2f,.3f,1,-2.2f,2.2f,1.0f,l,k);blk(1,-2.2f,2.2f,1.0f,.9f,-2.1f,1.5f,1.5f,15,4);pan(-.72f,-.05f,1.06f,1.36f,-2.2f,7);pan(.05f,.72f,1.06f,1.36f,-2.2f,7);
  pan(-.95f,-.78f,.62f,.95f,-2.23f,8);pan(.78f,.95f,.62f,.95f,-2.23f,8);pan(-.25f,.25f,.5f,.66f,-2.23f,2);pan(-1,1,.3f,.44f,-2.23f,3);}
static void out(int x,int y,int w,int h,FILE*f){for(int j=0;j<h;j++)fwrite(fb+(y+j)*W+x,1,w,f);}
int main(int c,char**v){rinit(256,192);FILE*f=fopen("gen/cars.raw","wb");
  // hero: 9 yaw poses x brake 0/1 at 9.6 m; cam height as the road camera
  for(int b=0;b<2;b++)for(int i=-4;i<=4;i++){rclear(0);float dep=12.4f;setcam(v3(0,3.8f,-dep),0,0);F=170;CX=128;CY=88;float a=i*.115f;cy_=cosf(a);sy_=sinf(a);roll=-i*.012f;yOff=0;hero(b);
    out(108,121,40,32,f);}
  long hero_end=ftell(f);
  // traffic: hatch, van at 6 distances (window: ground line fixed at bottom)
  float dp[5]={40,27,20,14.8,12.3};
  for(int k=0;k<2;k++)for(int i=0;i<5;i++){rclear(0);setcam(v3(0,3.8f,-dp[i]),0,0);cy_=1;sy_=0;roll=0;if(k)van();else hatch();
    int gy=88+(int)(3.8f*170/(dp[i]-(k?2.2f:1.7f))+1);int w=48,h=48;out(128-24,gy-48,w,h,f);}
  fclose(f);
  // ---- title picture: polygon beach, big car, extruded block logo
  #include "../gen/font.inc"
  rinit(256,192);rclear(2);F=230;CX=128;CY=112;setcam(v3(0,2.2f,-6.2f),0,0);
  V sun[14];for(int i=0;i<14;i++)sun[i]=v3(20+50*cosf(.5236f*i),70+50*sinf(.5236f*i),900);poly(sun,12,13,13,1);
  for(int i=0;i<5;i++){static float hx[]={-560,-420,-250,300,470},hh[]={70,110,60,50,90};V a=v3(hx[i]-120,0,1000),b=v3(hx[i],hh[i],1000),c=v3(hx[i]+130,0,1000),m=v3(hx[i]+20,0,1000);V p[3]={a,b,m},q[3]={m,b,c};poly(p,3,6,6,1);poly(q,3,7,7,1);}
  #define QD(x0,z0,x1,z1,x2,z2,x3,z3,c,bi) {V q[4]={v3(x0,0,z0),v3(x1,0,z1),v3(x2,0,z2),v3(x3,0,z3)};poly(q,4,c,c,bi);}
  QD(-900,-3.5f,900,-3.5f,900,900,-900,900,9,.9f) QD(-90,-3.5f,14,-3.5f,2,420,-90,420,10,.95f) QD(9,-3.5f,10.5f,-3.5f,3,420,2,420,1,.96f)
  QD(-40,-3.5f,-4.8f,-3.5f,-6,420,-300,420,11,.97f)
  QD(-4.2f,-3.5f,5,-3.5f,-.3f,420,-3.0f,420,12,1) QD(-4.7f,-3.5f,-4.2f,-3.5f,-3.0f,420,-3.5f,420,1,1.01f) QD(5,-3.5f,5.5f,-3.5f,.2f,420,-.3f,420,1,1.01f)
  for(int k=0;k<4;k++){float z=8+k*14.f,x=(k==0?-7.4f:-8.5f),h=k==0?4.6f:6;V t[4]={v3(x-.2f,0,z),v3(x+.2f,0,z),v3(x+.9f,h,z),v3(x+.65f,h,z)};poly(t,4,14,14,1.02f);
    for(int i=0;i<7;i++){float a=.8976f*i+.3f,c=cosf(a),d=sinf(a);V q[4]={v3(x+.8f,h,z),v3(x+.8f+1.1f*c,h+.5f,z+d),v3(x+.8f+2.3f*c,h-.5f,z+2*d),v3(x+.8f+1.f*c,h-.05f,z+d)};poly(q,4,i&1?11:7,i&1?11:7,1.03f);}}
  // car, remapped into the title palette
  unsigned char*bg=malloc(W*H);memcpy(bg,fb,W*H);rclear(255);setcam(v3(-.9f,2.5f,-8.6f),0,0);float a=.62f;cy_=cosf(a);sy_=sinf(a);roll=0;yOff=0;hero(0);
  static const int mp[16]={0,0,1,12,4,5,6,7,8,5,6,5,6,13,0,15};for(int i=0;i<W*H;i++)if(fb[i]!=255)bg[i]=mp[fb[i]];
  // logo
  rclear(255);F=300;CX=128;CY=96;setcam(v3(0,0,-60),0,0);const char*tx[2]={"TIDELINE","GT"};
  for(int l=0;l<2;l++){int n=strlen(tx[l]);float px=l?.86f:.86f,py=l?.86f:.78f;for(int g=0;g<n;g++)for(int y=0;y<7;y++)for(int x=0;x<5;x++)if(GL[tx[l][g]-'A'][y]>>(4-x)&1){
     float X0=(g*5.7f+x)*px+(l?8.3f:-20.2f)+(6-y)*.22f,Y0=(l?7.4f:14.2f)-y*py+(0),Z=0;(void)Z;int fr=l?14:1,sd=l?8:6;
     // extruded box: front, right side, underside
     V q[4]={v3(X0,Y0,0),v3(X0+px+.03f,Y0,0),v3(X0+px+.03f,Y0-py-.03f,0),v3(X0,Y0-py-.03f,0)};poly(q,4,fr,fr,1.05f);
     for(int e=1;e<=6;e++){float o=.12f*e;V r[4]={v3(X0+o,Y0-o,o),v3(X0+px+o,Y0-o,o),v3(X0+px+o,Y0-py-o,o),v3(X0+o,Y0-py-o,o)};poly(r,4,sd,sd,1);}}}
  for(int i=0;i<W*H;i++)if(fb[i]!=255)bg[i]=fb[i];
  f=fopen("gen/title.raw","wb");fwrite(bg,1,W*H,f);fclose(f);return 0;}
