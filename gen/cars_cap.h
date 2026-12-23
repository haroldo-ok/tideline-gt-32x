// original vehicle models, rendered to indexed sprites.  out: raw frames, 48x40 each
// sprite palette: 0 transparent 1 black 2 white 3 dkgrey 4 ltgrey 5 bodyA light 6 bodyA dark 7 glass 8 red lamp 9 bodyB light 10 bodyB dark 11 bodyC light 12 bodyC dark 13 yellow 14 shadow 15 cream
static float R_[9];static float SZ=1;static float yOff=0,roll=0;
static V X(float x,float y,float z){float c=cosf(roll),s=sinf(roll);float x2=x*c-y*s,y2=x*s+y*c;return v3(x2,y2+yOff,z);}
static float cy_,sy_;static V Y(float x,float y,float z){V a=X(x,y,z);return v3(a.x*cy_+a.z*sy_,a.y,-a.x*sy_+a.z*cy_);}
static float B0=1;
// tapered block: bottom rect (x half w0, z0..z1 at y0) to top rect (w1, z2..z3 at y1)
static void blk(float w0,float z0,float z1,float y0,float w1,float z2,float z3,float y1,int l,int k){grp(5);
  V a=Y(-w0,y0,z0),b=Y(w0,y0,z0),c=Y(w0,y0,z1),d=Y(-w0,y0,z1),e=Y(-w1,y1,z2),f=Y(w1,y1,z2),g=Y(w1,y1,z3),h=Y(-w1,y1,z3);
  f4(a,b,f,e,l,k);f4(b,c,g,f,l,k);f4(c,d,h,g,l,k);f4(d,a,e,h,l,k);f4(e,f,g,h,l,k);}
static void pan(float x0,float x1,float y0,float y1,float z,int c){V q[4]={Y(x0,y0,z),Y(x1,y0,z),Y(x1,y1,z),Y(x0,y1,z)};poly(q,4,c,c,B0*1.05f);}
static void wheel(float x,float z,float r,float w){grp(10);V p[10],q[10];for(int i=0;i<8;i++){float a=.7854f*i;p[i]=Y(x-w,r+r*sinf(a),z+r*cosf(a));q[i]=Y(x+w,r+r*sinf(a),z+r*cosf(a));}
  poly(p,8,3,3,B0);poly(q,8,3,3,B0);for(int i=0;i<8;i++){V t[4]={p[i],q[i],q[(i+1)%8],p[(i+1)%8]};poly(t,4,1,1,B0);}}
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
