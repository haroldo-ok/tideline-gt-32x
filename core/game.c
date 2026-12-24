/* Tideline GT rules, carried over from the Master System source (same constants at 30 ticks/s) */
#include "game.h"
Game G;Hi hi[8];u8 hi_new=8,hi_dirty;
static u32 seed=0x1D872B41;static int rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed>>16&255;}
static int iabs(int x){return x<0?-x:x;}
static void say(const char*s,int t){G.msg=s;G.msg_t=t;}
static void fx(int k,int t){if(G.sfx==SFX_HIT&&k!=SFX_HIT&&t<20&&G.shake)return;(void)t;G.sfx=k;G.sfx_seq++;}
static void beep(int p,int t){G.beep_p=p;G.beep_t=t;G.beep_seq++;}
static void song(int n){G.song=n;G.song_seq++;}
static const u8 trk[4]={1,2,4,5};static void play_track(void){song(G.demo?1:G.track<4?trk[G.track]:-1);}
static const char*const trk_name[5]={"SALT SPRAY","LANTERNS OUT","SUNDAY HARBOR","REDLINE MIRAGE","ENGINE ONLY"};
static void newcar(Tr*t,int d){int q=rnd()&63;t->d=d;t->x=q<21?-1330:q<42?0:1330;t->v=96+(rnd()&63);t->kind=rnd()&7;t->dx=0;}
/* ---- records */
static void hi_default(void){static const char dn[]="TIDSUNWAVBAYREEFOXKAILUZ";static const u8 ds[8]={141,143,146,150,112,108,76,73},dr[8]={0x35,0x32,0x37,0x30,0x23,0x20,0x11,0x10};int i,j;
  for(i=0;i<8;i++){for(j=0;j<3;j++)hi[i].n[j]=dn[i*3+j];hi[i].score=6500-i*650;hi[i].secs=ds[i];hi[i].route=dr[i];}}
#define HISZ 72
static u32 sum(const u8*b){u32 c=0x1D67;int i;for(i=8;i<HISZ;i++)c=((c<<1)|(c>>15&1))+b[i]&0xFFFF;return c;}
void hi_export(u8*b){int i,j;u32 c;for(i=0;i<HISZ;i++)b[i]=0;b[0]='T';b[1]='G';b[2]='X';b[3]='2';for(i=0;i<8;i++){u8*d=b+8+i*8;for(j=0;j<3;j++)d[j]=hi[i].n[j];d[3]=hi[i].route;d[4]=hi[i].score>>8;d[5]=hi[i].score;d[6]=hi[i].secs>>8;d[7]=hi[i].secs;}c=sum(b);b[4]=c>>8;b[5]=c;}
int hi_import(const u8*b){int i,j;u32 c=sum(b);if(b[0]!='T'||b[1]!='G'||b[2]!='X'||b[3]!='2'||b[4]!=(u8)(c>>8)||b[5]!=(u8)c)return 0;
  for(i=0;i<8;i++){const u8*d=b+8+i*8;for(j=0;j<3;j++)hi[i].n[j]=d[j];hi[i].route=d[3];hi[i].score=d[4]<<8|d[5];hi[i].secs=d[6]<<8|d[7];}return 1;}
/* ---- race */
static void enter(int s){G.stage=s;G.clip=0;G.pos=0;G.fade=12;}
static void race_start(void){int i;G.leg=G.posf=G.speed=G.carx=G.steer=G.drift=G.offroad=G.finished=G.timer_f=G.score=G.boost=G.shake=G.overs=G.close_calls=G.hits=G.total_t=G.msg_t=G.forks=G.lane=G.race_ticks=G.paused=0;
  G.pose=64;G.timer=50;enter(0);for(i=0;i<TN;i++)newcar(&G.tr[i],7000+i*5000);G.state=S_RACE;G.eng_on=1;G.eng_per=900;G.count=G.demo?0:60;play_track();}
static const Node*here(int o){const Stage*S=&stages[G.stage];return node_at(G.stage,G.clip?G.clip-1:-1,(G.clip?S->total-1:0)+G.pos+o);}
static void sim(void){int i,j,v8=G.speed>>8,maxv,want=0,dx,push,lim,k,clipn;const Stage*S=&stages[G.stage];const Node*N=here(4);u16 keys=G.keys;
  clipn=G.clip?S->branch:S->n;k=N->k;
  if(keys&K_LEFT)want=-16;else if(keys&K_RIGHT)want=16;
  if(G.demo){int goal=G.lane,bad,g2;
    if(!G.clip&&S->fork&&G.pos+90>clipn)goal=(G.demo_route>>G.leg)&1?1330:-1330;
    else for(j=0;j<3;j++){bad=0;for(i=0;i<TN;i++){g2=iabs(G.tr[i].x-goal);if(g2<800&&G.tr[i].d>1300&&G.tr[i].d<8500&&G.tr[i].v<v8+20)bad=1;}if(!bad)break;goal=goal==0?1330:goal>0?-1330:0;}
    G.lane=goal;dx=goal-G.carx+k*16;want=dx>200?16:dx<-200?-16:0;keys=K_B;}
  if(G.steer<want){G.steer+=4;if(G.steer>want)G.steer=want;}else if(G.steer>want){G.steer-=4;if(G.steer<want)G.steer=want;}
  maxv=G.boost?254:236;if(G.boost)G.boost--;G.brake=0;
  if(G.finished){G.speed=G.speed>1500?G.speed-420:0;G.brake=1;}
  else if(keys&(K_A|K_DOWN)){G.brake=1;G.speed=G.speed>900?G.speed-900:0;if(v8>140&&want&&!G.drift&&!G.offroad){G.drift=want>0?2:1;say("DRIFT",20);}}
  else if((keys&(K_B|K_C|K_UP))&&G.timer){if(v8<maxv)G.speed+=v8<90?560:v8<160?400:v8<215?210:G.boost?260:110;else if(v8>maxv)G.speed-=80;}
  else G.speed=G.speed>240?G.speed-240:0;
  if(G.speed>65279)G.speed=65279;
  if(G.drift){if(v8<110||G.offroad||(G.drift==2&&want<=0)||(G.drift==1&&want>=0))G.drift=0;else{fx(SFX_SKID,3);if(G.speed>20)G.speed-=36;G.score+=2;}}
  v8=G.speed>>8;
  push=(iabs(k)*(v8*v8>>8))>>8;if(k<0)push=-push;push+=push>>1;if(G.drift)push>>=1;
  dx=(iabs(G.steer)*(v8>130?130:v8));if(G.steer<0)dx=-dx;dx>>=5;dx+=dx>>2;if(G.drift)dx+=dx>>2;
  G.carx+=dx-push;
  lim=N->hw*25;if(G.carx>lim||G.carx<-lim){G.offroad=1;if(G.speed>26000)G.speed-=900;if(G.speed>6000)fx(SFX_ROUGH,3);}else G.offroad=0;
  lim+=420;if(lim>4000)lim=4000;if(G.carx>lim)G.carx=lim;if(G.carx<-lim)G.carx=-lim;
  {int p=64+(G.drift?(G.drift==2?64:-64):G.steer*2);G.pose+=(p-G.pose)/3+(p>G.pose)-(p<G.pose);}   /* 0..128, was 9 poses */
  if(G.shake)G.shake--;
  for(i=0;i<TN;i++){Tr*t=&G.tr[i];int dv=v8-t->v,o=t->d;t->d-=dv+(dv>>3);
    if(t->d<200||t->d>40000){if(G.finished||(!G.clip&&G.pos+150>clipn&&S->fork))t->d=40000;else newcar(t,22000+rnd()*60);continue;}
    for(j=0;j<TN;j++)if(j!=i&&G.tr[j].x==t->x&&G.tr[j].d>t->d&&G.tr[j].d-t->d<1100&&t->v>G.tr[j].v)t->v=G.tr[j].v;   /* traffic queues instead of overlapping */
    dx=iabs(G.carx-t->x);
    if(o>1600&&t->d<=2050&&t->d>1250&&dx<700){
      if(o>1950){G.speed=(t->v-30)<<8;t->d=2150;G.hits++;G.shake=10;G.boost=0;G.drift=0;fx(SFX_HIT,24);say("WATCH IT!",30);}
      else G.carx+=G.carx>t->x?160:-160;}
    else if(o>1600&&t->d<=1600&&dx<1250){G.close_calls++;G.boost=45;G.score+=100;beep(6,5);say("CLOSE CALL! BOOST",30);}
    else if(o>1600&&t->d<=1600){G.overs++;G.score+=20;}}
  {int bd=1<<20;G.pass_vol=0;for(i=0;i<TN;i++){Tr*t=&G.tr[i];int e=iabs(t->d-1300);if(e<bd&&e<2200){bd=e;G.pass_vol=(2200-e)>>4;G.pass_pan=t->x>G.carx?1:-1;}}}
  G.posf+=v8;if(G.speed)G.score+=v8>>7;if(G.score>65535)G.score=65535;
  if(G.posf>=256){G.posf-=256;
    if(G.pos+1>=clipn){
      if(G.clip){int b=(G.leg<<1)+1+(G.clip==2);G.leg++;enter(b);G.timer+=G.leg==3?37:36;if(G.timer>99)G.timer=99;for(i=0;i<TN;i++)newcar(&G.tr[i],9000+i*5000);say("CHECKPOINT! TIME EXTENDED",60);beep(5,16);}
      else if(S->fork){G.route[G.leg]=G.carx>0;G.forks=G.leg+1;G.clip=G.carx>0?2:1;G.pos=0;}
      else{G.speed=0;}}
    else G.pos++;}
  if(!G.finished&&!S->fork&&G.pos>=S->n-64){G.finished=1;G.score+=G.timer*50;if(G.score>65535)G.score=65535;say("FINISH!",200);fx(SFX_SKID,20);}
  if(!G.finished&&(G.speed||G.timer)){G.total_t+=2;G.timer_f+=2;if(G.timer_f>=60){G.timer_f=0;if(G.timer){G.timer--;if(G.timer&&G.timer<6)beep(10,4);if(!G.timer)say("OUT OF TIME",120);}}}
  {int g=v8<50?v8:v8<95?v8-32:v8<145?v8-68:v8<195?v8-108:v8-148;G.eng_per=G.finished?900-v8:900-g*7;}}
static int hi_rank(void){int i;for(i=0;i<8;i++)if(G.score>hi[i].score)break;return i;}
static void to_title(void){G.state=S_TITLE;G.ticks=0;G.stage=0;G.demo=0;G.eng_on=0;song(0);}
static void to_table(void){G.state=S_TABLE;G.ticks=0;}
void game_init(void){hi_default();to_title();}
void game_tick(u16 pad){int k,i;G.press=pad&~G.keys;G.keys=pad;k=G.press;G.ticks++;rnd();if(G.msg_t)G.msg_t--;if(G.fade)G.fade--;
  switch(G.state){
  case S_TITLE:if(k&(K_START|K_B|K_C)){G.state=S_MUSIC;G.ticks=0;play_track();}else if(k&K_A){hi_new=8;to_table();}else if(G.ticks>450){hi_new=8;to_table();}break;
  case S_MUSIC:if(k&K_UP){G.track=G.track?G.track-1:4;play_track();}if(k&K_DOWN){G.track=G.track<4?G.track+1:0;play_track();}if(k&K_A)to_title();else if(k&(K_START|K_B|K_C)){beep(6,8);race_start();}break;
  case S_TABLE:if(k){to_title();}else if(hi_new==8&&G.ticks>210){G.demo=1;G.demo_route=rnd();race_start();}break;
  case S_RACE:
    if(G.demo&&(k&(K_START|K_B))){to_title();break;}
    if(k&K_START){G.paused^=1;G.eng_on=!G.paused;}
    if(G.paused)break;
    if(G.count){if(G.count%20==0)beep(14,8);if(!--G.count){beep(7,20);say("GO!",30);}break;}
    G.race_ticks++;sim();
    if((G.finished||!G.timer)&&!G.speed){G.eng_on=0;if(G.demo){to_title();break;}G.state=S_RESULT;G.ticks=0;song(G.finished?3:0);}break;
  case S_RESULT:if(G.ticks>30&&(k&(K_START|K_B|K_C))){int r=hi_rank();hi_new=r;if(r<8){for(i=7;i>r;i--)hi[i]=hi[i-1];hi[r].score=G.score;hi[r].secs=G.total_t/60;hi[r].route=G.forks<<4;for(i=0;i<G.forks;i++)if(G.route[i])hi[r].route|=1<<i;hi[r].n[0]=hi[r].n[1]=hi[r].n[2]='A';G.cur=0;G.state=S_ENTRY;G.ticks=0;}else to_table();}break;
  case S_ENTRY:{static u8 rep;char*c=&hi[hi_new].n[G.cur];if(pad&(K_UP|K_DOWN)){if(++rep>10){rep=8;k|=pad&(K_UP|K_DOWN);}}else rep=0;
    if(k&K_UP){*c=*c=='Z'?' ':*c==' '?'A':*c+1;beep(12,2);G.ticks=0;}if(k&K_DOWN){*c=*c=='A'?' ':*c==' '?'Z':*c-1;beep(12,2);G.ticks=0;}
    if(k&(K_A|K_LEFT)){if(G.cur)G.cur--;}else if(k&(K_START|K_B|K_C|K_RIGHT)){beep(6,6);if(G.cur<2)G.cur++;else if(!(k&K_RIGHT)){hi_dirty=1;to_table();}}}break;
  }}
/* ---- picture */
const u8*game_palette(int st){return stage_pal[st][0];}
void game_view(void){static Car c[TN];Car h;const Stage*S=&stages[G.stage];int i,race=G.state==S_RACE||G.state==S_RESULT;int M=S->total-1,b=G.clip?G.clip-1:-1;
  h.recol=0;h.hop=0;h.on=1;
  if(!race){int t=(int)(G.state==S_TITLE?G.ticks:0)*40+30*256;h.idx=t+(10*256*5/11);h.u=0;h.branch=0;h.mesh=MESH_HERO;h.yaw=(sintab[(G.ticks*4)&1023]*150)>>14;view_course(0,-1,t,0,0,c,0,&h,560);dl.stage=0;G.stage=0;return;}
  {int idx=(G.clip?M+G.pos:G.pos)*256+G.posf,u=G.carx*5/8;
    for(i=0;i<TN;i++){Tr*t=&G.tr[i];Car*k=&c[i];k->idx=idx+t->d*10/11;k->u=t->x*5/8;k->yaw=0;k->on=t->d<26000?t->d<1344?2:1:0;k->mesh=(t->kind&1)?MESH_VAN:MESH_HATCH;k->recol=t->kind>>1;k->hop=0;k->branch=G.clip?G.clip-1:t->x>=0;if(!S->fork&&(k->idx>>8)>=M)k->on=0;}
    h.idx=idx+1222;h.u=u;h.branch=G.clip?G.clip-1:G.carx>0;h.yaw=((G.pose-64)*75)>>6;h.mesh=G.brake?MESH_HEROBRK:MESH_HERO;h.hop=G.offroad&&G.speed>4000?(G.ticks&2)*8:0;
    if(!S->fork||G.clip||(h.idx>>8)<M)h.branch=G.clip?G.clip-1:0;
    {int eye=973;if(G.shake)eye+=(G.ticks&1)?20:-20;
     {const int on=(!G.clip&&(h.idx>>8)>=M);if(!S->fork)b=-1;view_course(G.stage,b,idx,u*3/4,(G.pose-64)/10,c,TN,0,eye);
      if(on)h.branch=G.carx>0;
      draw_player(G.stage,&h);for(i=0;i<TN;i++)if(c[i].on==2)draw_player(G.stage,&c[i]);}
     if((G.drift||(G.offroad&&G.speed>8192)))for(i=0;i<6;i++){int a=(G.ticks*3+i*5)%15;puff(G.stage,h.branch,h.idx-200-a*20,u+(i&1?200:-200)-(G.pose-64)*2,20+a*7,12+a*4,G.offroad?32+6+(a>7?32:0):32+(a>7?64:32)+1);}
     if(G.boost&&!G.offroad)for(i=0;i<2;i++)puff(G.stage,h.branch,h.idx-215,u+(i?115:-115)-(G.pose-64)*2,75,18+(G.ticks+i)%3*9,2);}
  }}
static char nb[8];static const char*num(u32 v,int w){nb[w]=0;while(w--){nb[w]='0'+v%10;v/=10;}return nb;}
#define T_(x,y,s,z,c) gtext(fb,p,x,y,s,z,c)
#define C_(y,s,z,c) gctext(fb,p,y,s,z,c)
/* the HUD draws from a snapshot, so the next tick can already be running */
static const Game*hg;
#define G (*hg)
static void table(u8*fb,int p){int i,j;char s[4];gdim(fb,p,24,58,272,136);C_(66,"BEST TIDELINERS",2,2);T_(56,88,"NAME   SCORE   SECS   ROUTE",1,4);
  for(i=0;i<8;i++){int y=100+i*11,c=i==hi_new?2:1;s[3]=0;T_(40,y,num(i+1,1),1,c);for(j=0;j<3;j++)s[j]=hi[i].n[j];T_(56,y,s,1,c);T_(98,y,num(hi[i].score,5),1,c);T_(146,y,num(hi[i].secs,3),1,c);for(j=0;j<3;j++)s[j]=j<(hi[i].route>>4)?((hi[i].route>>j)&1?'R':'L'):'-';T_(188,y,s,1,c);}}
void game_hud(const Game*state_,u8*fb,int p){int i;const Stage*S;hg=state_;S=&stages[G.stage];
  switch(G.state){
  case S_TITLE:glogo(fb,p,14,14,"TIDELINE",6,2,35);glogo(fb,p,232,60,"GT",6,3,35);if(G.ticks&16)C_(190,"PRESS START",2,1);C_(212,"B MUSIC AND DRIVE   A RECORDS",1,4);break;
  case S_MUSIC:gdim(fb,p,60,58,200,136);C_(68,"CHOOSE YOUR MUSIC",1,2);for(i=0;i<5;i++)T_(82,(i==G.track?88:92)+i*20,trk_name[i],i==G.track?2:1,i==G.track?2:1);grect(fb,p,68+((G.ticks>>3)&1),91+G.track*20,8,8,3);break;
  case S_TABLE:table(fb,p);break;
  case S_ENTRY:{char s[2];s[1]=0;gdim(fb,p,40,58,240,130);C_(68,"NEW RECORD!",2,2);C_(92,"ENTER YOUR INITIALS",1,1);for(i=0;i<3;i++){s[0]=hi[hi_new].n[i];if(i!=G.cur||(G.ticks&15)<11)T_(100+i*44,112,s,5,i==G.cur?2:1);}C_(166,"UP/DOWN LETTER   B NEXT   A BACK",1,4);}break;
  case S_RACE:{int v=G.speed>>8,n;const char*t;
    T_(8,6,"TIME",1,2);T_(8,16,num(G.timer,2),3,G.timer<10&&(G.ticks&8)?3:1);T_(224,6,"SCORE",1,2);T_(260,6,num(G.score,5),1,1);
    T_(224,18,"STAGE",1,2);T_(260,18,num(G.leg+1,1),1,1);T_(266,18,"/4",1,1);
    t=S->name;for(n=0;t[n];n++);if(G.race_ticks<100||G.fade||(G.pos<60&&!G.clip))C_(40,t,2,1);
    /* course progress + route tree */
    grect(fb,p,72,10,140,3,32);{int L=S->n+S->branch,q=(G.clip?S->n+G.pos:G.pos)*140/L;grect(fb,p,72,10,q>140?140:q,3,4);if(S->fork)grect(fb,p,72+S->n*140/L,7,2,9,2);grect(fb,p,72+q-1,8,3,7,3);}
    for(i=0;i<=G.leg&&i<4;i++){int y=30+i*7,o=0,j;for(j=0;j<i;j++)o+=G.route[j]?6:-6;grect(fb,p,284+o,y,5,5,i==G.leg?3:1);}
    /* speed: number and rev bar */
    T_(222,196,num(v+(v>>3),3),3,G.boost?2:1);T_(282,210,"KPH",1,2);{int g=v<50?v*36/50:v<95?(v-50)*36/45:v<145?(v-95)*36/50:v<195?(v-145)*36/50:(v-195)*36/60;int gear=v<50?1:v<95?2:v<145?3:v<195?4:5;for(i=0;i<18;i++)grect(fb,p,222+i*4,188-(i>>2),3,4+(i>>2),i*2<=g&&v?(i>14?3:i>10?2:4):32);T_(300,186,num(gear,1),2,1);}
    if(G.count){C_(92,num((G.count+19)/20,1),6,2);C_(62,trk_name[G.track],1,4);}
    if(G.msg_t){for(n=0;G.msg[n];n++);C_(60,G.msg,n<9?3:2,2);};
    if(G.demo&&(G.ticks&16))C_(206,"DEMO - PRESS START",1,1);
    if(G.paused){gdim(fb,p,100,90,120,34);C_(98,"PAUSED",3,1);}
    if(!G.clip&&S->fork&&G.pos+110>S->n&&(G.ticks&8)){T_(40,70,"LEFT",2,2);T_(236,70,"RIGHT",2,2);T_(16,88,stages[G.leg*2+1].name,1,1);{const char*r=stages[G.leg*2+2].name;for(n=0;r[n];n++);T_(308-n*6,88,r,1,1);}}
    if(G.stage==5)for(i=0;i<36;i++){int z=1+(i&3),a=(i*73+(int)G.race_ticks*z*(1+(v>>6))/2)%224,b=((i*151+(int)G.race_ticks*z/2-G.carx/40*z)&511)*5/8;if(b>=0&&b<318)grect(fb,p,b,a<222?a:221,z>2?2:1,z>2?2:1,1);}
    if(G.fade)for(i=0;i<G.fade*9;i++){grect(fb,p,0,i,320,1,32);grect(fb,p,0,223-i,320,1,32);}
    }break;
  case S_RESULT:gdim(fb,p,30,24,260,150);C_(32,G.finished?(G.stage==5?"AURORA PASS CONQUERED":"LANTERN CAUSEWAY CONQUERED"):"OUT OF TIME - TRY AGAIN",G.finished&&G.stage!=5?1:2,2);
    {static const char*const l[5]={"SCORE","DRIVE TIME","OVERTAKES","CLOSE CALLS","BUMPS"};int v[5];v[0]=G.score;v[1]=G.total_t/60;v[2]=G.overs+G.close_calls;v[3]=G.close_calls;v[4]=G.hits;for(i=0;i<5;i++){T_(56,58+i*18,l[i],1,4);T_(196,54+i*18,num(v[i],5),2,1);}}if(G.ticks&16)C_(156,"PRESS START",1,1);break;}}
