/* Tideline GT rules, carried over from the Master System source (same constants at 30 ticks/s) */
#include "game.h"
Game G;Hi hi[8];u8 hi_new=8,hi_dirty;u16 ta[8];
static u32 seed=0x1D872B41;static int rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed>>16&255;}
static int iabs(int x){return x<0?-x:x;}
static void say(const char*s,int t){G.msg=s;G.msg_t=t;}
static void fx(int k,int t){if(G.sfx==SFX_HIT&&k!=SFX_HIT&&t<20&&G.shake)return;(void)t;G.sfx=k;G.sfx_seq++;}
static void beep(int p,int t){G.beep_p=p;G.beep_t=t;G.beep_seq++;}
static void song(int n){G.song=n;G.song_seq++;}
static const u8 trk[4]={1,2,4,5};static void play_track(void){song(G.demo?1:G.track<4?trk[G.track]:-1);}
static const char*const trk_name[5]={"SALT SPRAY","LANTERNS OUT","SUNDAY HARBOR","REDLINE MIRAGE","ENGINE ONLY"};
/* levels: easy, normal, hard.  cars: Tern, Skua, Plover */
static const s8 lv_t0[3]={8,0,-2},lv_tx[3]={6,0,-1};static const u8 lv_v[3]={120,96,84},rv_base[3]={210,224,229},c_top[3]={236,244,229};
/* each course has its own mix of traffic */
static const u8 mixes[8][4]={{0,1,4,0},{2,0,4,1},{1,4,0,2},{3,4,0,1},{2,4,1,0},{0,1,2,0},{3,4,0,1},{0,4,2,1}};
static void newcar(Tr*t,int d){int q=rnd()&63;t->d=d;t->x=q<21?-1330:q<42?0:1330;t->v=lv_v[G.gl]+(rnd()&63);t->kind=mixes[G.stage][rnd()&3];t->col=rnd()%5;t->dx=0;}
static void spawn(int d0,int dd){int i;for(i=0;i<TN;i++){if(i==0&&G.gm==M_DUEL)continue;if(i<G.cars)newcar(&G.tr[i],d0+i*dd);else G.tr[i].d=0;}}
static void chain(void){if(G.combo<9)G.combo++;G.combo_t=120;if(G.combo>G.best_combo)G.best_combo=G.combo;}
static void points(int n){G.score+=n;if(G.score>99999)G.score=99999;}
static char cm[]="CLOSE CALL X2";
/* ---- records */
static void hi_default(void){static const char dn[]="TIDSUNWAVBAYREEFOXKAILUZ";static const u8 ds[8]={141,143,146,150,112,108,76,73},dr[8]={0x35,0x32,0x37,0x30,0x23,0x20,0x11,0x10};int i,j;
  for(i=0;i<8;i++){for(j=0;j<3;j++)hi[i].n[j]=dn[i*3+j];hi[i].score=6500-i*650;hi[i].secs=ds[i];hi[i].route=dr[i];}}
#define HISZ 72
static u32 sum(const u8*b,int i,int n){u32 c=0x1D67;for(;i<n;i++)c=(((c<<1)|(c>>15&1))+b[i])&0xFFFF;return c;}
/* bytes 0-71 are the record table, unchanged from earlier versions; 72-95 the time attack times, with a checksum of their own */
void save_export(u8*b){int i,j;u32 c;for(i=0;i<SAVESZ;i++)b[i]=0;b[0]='T';b[1]='G';b[2]='X';b[3]='2';for(i=0;i<8;i++){u8*d=b+8+i*8;for(j=0;j<3;j++)d[j]=hi[i].n[j];d[3]=hi[i].route;d[4]=hi[i].score>>8;d[5]=hi[i].score;d[6]=hi[i].secs>>8;d[7]=hi[i].secs;}c=sum(b,8,HISZ);b[4]=c>>8;b[5]=c;
  b[72]='T';b[73]='A';for(i=0;i<8;i++){b[76+i*2]=ta[i]>>8;b[77+i*2]=ta[i];}c=sum(b,76,92);b[74]=c>>8;b[75]=c;}
int save_import(const u8*b){int i,j,ok=1;u32 c=sum(b,8,HISZ);
  if(b[0]!='T'||b[1]!='G'||b[2]!='X'||b[3]!='2'||b[4]!=(u8)(c>>8)||b[5]!=(u8)c){ok=0;hi_default();}
  else for(i=0;i<8;i++){const u8*d=b+8+i*8;for(j=0;j<3;j++)hi[i].n[j]=d[j];hi[i].route=d[3];hi[i].score=d[4]<<8|d[5];hi[i].secs=d[6]<<8|d[7];}
  c=sum(b,76,92);if(b[72]!='T'||b[73]!='A'||b[74]!=(u8)(c>>8)||b[75]!=(u8)c){ok=0;for(i=0;i<8;i++)ta[i]=0xFFFF;}else for(i=0;i<8;i++)ta[i]=b[76+i*2]<<8|b[77+i*2];return ok;}
/* ---- race */
static void enter(int s){G.stage=s;G.clip=0;G.pos=0;G.fade=12;}
static void race_start(void){G.leg=G.posf=G.speed=G.carx=G.steer=G.drift=G.offroad=G.finished=G.timer_f=G.score=G.boost=G.shake=G.overs=G.close_calls=G.hits=G.total_t=G.msg_t=G.forks=G.lane=G.race_ticks=G.paused=0;
  G.combo=G.combo_t=G.best_combo=G.drift_n=G.rwin=G.newbest=0;G.gm=G.demo?M_TOUR:G.mode;G.gl=G.demo||G.gm==M_TIME?1:G.level;G.cars=G.gm==M_TIME?0:G.gm==M_DUEL?6:G.gl==2?7:G.gl?6:4;
  G.rgap=2900;G.rspd=0;G.rlane=1330;G.rlt=90;
  G.pose=64;G.timer=G.gm==M_TIME?99:50+lv_t0[G.gl];enter(G.gm==M_TIME?G.course:0);spawn(7000,5000);if(G.gm==M_DUEL){Tr*t=&G.tr[0];t->d=2900;t->x=1330;t->kind=5;t->v=0;}
  G.state=S_RACE;G.eng_on=1;G.eng_per=900;G.count=G.demo?0:60;play_track();}
/* Marlow: holds a pace set by the level, eases off in bends and when far ahead, digs in when behind */
static void rival_drive(int v8,int k){Tr*t=&G.tr[0];int j,v=G.rspd>>8,tv=rv_base[G.gl],dx,g=G.rgap;
  tv-=iabs(k)>>3;if(g>9600)tv-=22;else if(g<-12000)tv+=G.gl?25:20;else if(g<-3000)tv+=G.gl?18:12;if(tv>252)tv=252;
  if(v<tv)G.rspd+=v<90?545:v<160?390:v<215?215:120;else G.rspd=G.rspd>150?G.rspd-150:0;
  if(!--G.rlt){j=rnd();G.rlt=50+(j&63);G.rlane=j<86?-1330:j<172?0:1330;if(G.gl==2&&g>2400&&g<7000&&(rnd()&1))G.rlane=G.carx<-660?-1330:G.carx>660?1330:0;}   /* hard: closes the door */
  for(j=1;j<G.cars;j++){dx=G.tr[j].x-G.rlane;if(G.tr[j].d&&dx<700&&dx>-700&&G.tr[j].d>g&&G.tr[j].d<g+3600)G.rlane=G.rlane==0?1330:G.rlane>0?-1330:0;}
  dx=G.carx-t->x;if(g>-1500&&g<2100&&dx<950&&dx>-950){G.rlane=G.carx>0?-1330:1330;if(g<1600&&v>v8)G.rspd=v8<<8;}      /* gives you room alongside */
  dx=G.rlane-t->x;t->x+=dx>44?44:dx<-44?-44:dx;t->v=G.rspd>>8;t->kind=5;}
/* into the next course: called when the route map closes */
static void next_leg(void){G.leg++;enter(G.next);G.timer+=(G.leg==3?37:36)+lv_tx[G.gl];if(G.timer>99)G.timer=99;spawn(9000,5000);if(G.gm==M_DUEL)G.tr[0].d=0;G.state=S_RACE;G.eng_on=1;say("TIME EXTENDED!",60);beep(5,16);}
static const Node*here(int o){const Stage*S=&stages[G.stage];return node_at(G.stage,G.clip?G.clip-1:-1,(G.clip?S->total-1:0)+G.pos+o);}
static void sim(void){int i,j,v8=G.speed>>8,maxv,want=0,dx,push,lim,k,clipn;const Stage*S=&stages[G.stage];const Node*N=here(4);u16 keys=G.keys;
  clipn=G.clip?S->branch:S->n;k=N->k;
  if(keys&K_LEFT)want=-16;else if(keys&K_RIGHT)want=16;
  if(G.demo){int goal=G.lane,bad,g2;
    if(!G.clip&&S->fork&&G.pos+90>clipn)goal=(G.demo_route>>G.leg)&1?1330:-1330;
    else for(j=0;j<3;j++){bad=0;for(i=0;i<G.cars;i++){g2=iabs(G.tr[i].x-goal);if(g2<800&&G.tr[i].d>1300&&G.tr[i].d<8500&&G.tr[i].v<v8+20)bad=1;}if(!bad)break;goal=goal==0?1330:goal>0?-1330:0;}
    G.lane=goal;dx=goal-G.carx+k*16;want=dx>200?16:dx<-200?-16:0;keys=K_B;}
  if(G.steer<want){G.steer+=4;if(G.steer>want)G.steer=want;}else if(G.steer>want){G.steer-=4;if(G.steer<want)G.steer=want;}
  maxv=G.boost?254:c_top[G.car];if(G.boost)G.boost--;G.brake=0;
  if(G.finished){G.speed=G.speed>1500?G.speed-420:0;G.brake=1;}
  else if(keys&(K_A|K_DOWN)){G.brake=1;G.speed=G.speed>900?G.speed-900:0;if(v8>140&&want&&!G.drift&&!G.offroad){G.drift=want>0?2:1;say("DRIFT!",20);}}
  else if((keys&(K_B|K_C|K_UP))&&G.timer){if(v8<maxv){int a=v8<90?560:v8<160?400:v8<215?210:G.boost?260:110;if(G.car==1)a-=a>>2;else if(G.car==2)a+=a>>2;G.speed+=a;}else if(v8>maxv)G.speed-=80;}
  else G.speed=G.speed>240?G.speed-240:0;
  if(G.speed>65279)G.speed=65279;
  if(G.drift){if(v8<110||G.offroad||(G.drift==2&&want<=0)||(G.drift==1&&want>=0))G.drift=0;else{fx(SFX_SKID,3);if(G.speed>20)G.speed-=36;points(G.combo?G.combo*2:2);if(G.drift_n<200&&++G.drift_n==12){chain();if(G.combo>1)beep(9-G.combo/2,4);}if(G.combo)G.combo_t=120;}}else G.drift_n=0;
  if(G.combo_t&&!--G.combo_t)G.combo=0;
  v8=G.speed>>8;
  push=(iabs(k)*(v8*v8>>8))>>8;if(k<0)push=-push;push+=push>>1;if(G.car==1)push+=push>>3;else if(G.car==2)push-=push>>2;if(G.drift)push>>=1;
  dx=(iabs(G.steer)*(v8>130?130:v8));if(G.steer<0)dx=-dx;dx>>=5;dx+=dx>>2;if(G.drift)dx+=dx>>2;
  G.carx+=dx-push;
  lim=N->hw*25;if(G.carx>lim||G.carx<-lim){G.offroad=1;if(G.speed>26000)G.speed-=900;if(G.speed>6000)fx(SFX_ROUGH,3);}else G.offroad=0;
  lim+=420;if(lim>4000)lim=4000;if(G.carx>lim)G.carx=lim;if(G.carx<-lim)G.carx=-lim;
  {int p=64+(G.drift?(G.drift==2?64:-64):G.steer*2);G.pose+=(p-G.pose)/3+(p>G.pose)-(p<G.pose);}   /* 0..128, was 9 poses */
  if(G.shake)G.shake--;
  if(G.gm==M_DUEL)rival_drive(v8,k);
  for(i=0;i<G.cars;i++){Tr*t=&G.tr[i];int dv=v8-t->v,o=t->d,rv=i==0&&G.gm==M_DUEL;
    if(rv){G.rgap-=dv+(dv>>3);if(G.rgap<640||G.rgap>30000){t->d=0;continue;}t->d=G.rgap;}
    else{t->d-=dv+(dv>>3);
      if(t->d<200||t->d>40000){if(G.finished||(!G.clip&&G.pos+150>clipn&&S->fork))t->d=40000;else newcar(t,22000+rnd()*60);continue;}
      for(j=0;j<G.cars;j++)if(j!=i&&G.tr[j].x==t->x&&G.tr[j].d>t->d&&G.tr[j].d-t->d<1100&&t->v>G.tr[j].v)t->v=G.tr[j].v;}   /* traffic queues instead of overlapping */
    dx=iabs(G.carx-t->x);
    if(o>1600&&t->d<=2050&&t->d>1250&&dx<(t->kind==4?520:700)){
      if(o>1950){G.speed=t->v>30?(t->v-30)<<8:0;t->d=2150;if(rv)G.rgap=2150;G.hits++;G.combo=G.combo_t=0;G.shake=10;G.boost=0;G.drift=0;fx(SFX_HIT,24);say("WATCH IT!",30);}
      else G.carx+=G.carx>t->x?160:-160;}
    else if(o>1600&&t->d<=1600&&dx<1250){G.close_calls++;G.boost=45;chain();points(G.combo*100);beep(7-G.combo/2,5);cm[12]='0'+G.combo;say(G.combo>1?cm:"CLOSE CALL! BOOST",30);}
    else if(o>1600&&t->d<=1600){G.overs++;points(20);}}
  {int bd=1<<20;G.pass_vol=0;for(i=0;i<G.cars;i++){Tr*t=&G.tr[i];int e=iabs(t->d-1300);if(!t->d)continue;if(e<bd&&e<2200){bd=e;G.pass_vol=(2200-e)>>4;G.pass_pan=t->x>G.carx?1:-1;}}}
  G.posf+=v8;if(G.speed)points(v8>>7);
  if(G.posf>=256){G.posf-=256;
    if(G.pos+1>=clipn){
      if(G.clip){G.next=(G.leg<<1)+1+(G.clip==2);
        if(G.gm==M_TIME){G.finished=1;G.speed=0;G.posf=0;}                      /* the tunnel is the line */
        else if(G.demo)next_leg();else{G.state=S_MAP;G.ticks=0;G.eng_on=0;beep(5,16);}
        return;}
      else if(S->fork){G.route[G.leg]=G.carx>0;G.forks=G.leg+1;G.clip=G.carx>0?2:1;G.pos=0;}
      else{G.speed=0;}}
    else G.pos++;}
  if(!G.finished&&!S->fork&&G.pos>=S->n-64){G.finished=1;G.fgap=(G.rgap-1600)>>7;G.rwin=G.fgap<=0;if(G.gm!=M_TIME)points(G.timer*50);if(G.gm==M_DUEL&&G.rwin)points(1500);say(G.gm!=M_DUEL?"FINISH!":G.rwin?"YOU BEAT MARLOW!":"MARLOW WINS",200);fx(SFX_SKID,20);}
  if(!G.finished&&(G.speed||G.timer)){G.total_t+=2;G.timer_f+=2;if(G.timer_f>=60){G.timer_f=0;if(G.timer&&G.gm!=M_TIME){G.timer--;if(G.timer&&G.timer<6)beep(10,4);if(!G.timer)say("OUT OF TIME",120);}}}
  {int g=v8<50?v8:v8<95?v8-32:v8<145?v8-68:v8<195?v8-108:v8-148;G.eng_per=G.finished?900-v8:900-g*7;if(G.car==1)G.eng_per+=G.eng_per>>4;else if(G.car==2)G.eng_per-=G.eng_per>>4;}}   /* the big car growls, the small one buzzes */
static int hi_rank(void){int i;for(i=0;i<8;i++)if(G.score>hi[i].score)break;return i;}
static void to(int st){G.state=st;G.ticks=0;}
static void to_title(void){to(S_TITLE);G.stage=0;G.demo=0;G.eng_on=0;G.paused=0;song(0);}
static void to_mode(void){to(S_MODE);G.paused=0;G.stage=0;G.demo=0;G.eng_on=0;song(0);}
void game_init(void){int i;render_init();hi_default();for(i=0;i<8;i++)ta[i]=0xFFFF;G.level=1;to_title();}
#define YES (K_START|K_B|K_C)
static void move(void){beep(12,2);}
void game_tick(u16 pad){int k,i;G.press=pad&~G.keys;G.keys=pad;k=G.press;G.ticks++;rnd();if(G.msg_t)G.msg_t--;if(G.fade)G.fade--;
  switch(G.state){
  case S_TITLE:if(k&YES){beep(6,6);to(S_MODE);}else if(k&K_A){hi_new=8;to(S_TABLE);}else if(G.ticks>450){hi_new=8;to(S_TABLE);}break;
  case S_MODE:if(k&K_UP){G.mode=G.mode?G.mode-1:2;move();}if(k&K_DOWN){G.mode=G.mode<2?G.mode+1:0;move();}
    if(k&(K_LEFT|K_RIGHT)){int d=k&K_RIGHT?1:-1;if(G.mode==M_TIME)G.course=(G.course+d)&7;else G.level=G.level+d>2?0:G.level+d<0?2:G.level+d;move();}
    if(k&K_A)to_title();else if(k&YES){beep(6,6);to(S_CARS);}break;
  case S_CARS:if(k&(K_LEFT|K_UP)){G.car=G.car?G.car-1:2;move();}if(k&(K_RIGHT|K_DOWN)){G.car=G.car<2?G.car+1:0;move();}
    if(k&K_A)to(S_MODE);else if(k&YES){beep(6,6);to(S_MUSIC);play_track();}break;
  case S_MUSIC:if(k&K_UP){G.track=G.track?G.track-1:4;play_track();}if(k&K_DOWN){G.track=G.track<4?G.track+1:0;play_track();}if(k&K_A){to(S_CARS);song(0);}else if(k&YES){beep(6,8);race_start();}break;
  case S_TABLE:if(k){to_title();}else if(hi_new==8&&G.ticks>210){G.demo=1;G.demo_route=rnd();race_start();}break;
  case S_RACE:
    if(G.demo&&k){to_title();break;}
    if((k&K_START)&&!G.finished){G.paused^=1;G.eng_on=!G.paused;}
    if(G.paused){if(k&K_A)to_mode();break;}
    if(G.count){if(G.count%20==0)beep(14,8);if(!--G.count){beep(7,20);say("GO!",30);}break;}
    G.race_ticks++;sim();if(G.state!=S_RACE)break;
    if((G.finished||!G.timer)&&!G.speed){G.eng_on=0;if(G.demo){to_title();break;}
      if(G.gm==M_TIME){int t=G.total_t>65534?65534:G.total_t;if(t<ta[G.stage]){ta[G.stage]=t;G.newbest=1;hi_dirty=1;}to(S_TIMES);song(3);break;}
      if(G.gl==2)points(G.score>>2);else if(!G.gl)G.score-=G.score>>2;
      song(G.finished?3:0);to(G.finished?S_END:S_RESULT);}break;
  case S_MAP:if(G.ticks>75||(G.ticks>12&&(k&YES)))next_leg();break;
  case S_END:if(G.ticks>270||(G.ticks>30&&(k&YES)))to(S_RESULT);break;
  case S_TIMES:if(G.ticks>20&&(k&YES)){beep(6,6);to_mode();}break;
  case S_RESULT:if(G.ticks>30&&(k&YES)){int r=hi_rank();hi_new=r;if(r<8){for(i=7;i>r;i--)hi[i]=hi[i-1];hi[r].score=G.score>65535?65535:G.score;hi[r].secs=G.total_t/60;hi[r].route=G.forks<<4|(G.gl==2?0x80:G.gl?0:0x40);for(i=0;i<G.forks;i++)if(G.route[i])hi[r].route|=1<<i;hi[r].n[0]=hi[r].n[1]=hi[r].n[2]='A';G.cur=0;to(S_ENTRY);}else to(S_TABLE);}break;
  case S_ENTRY:{static u8 rep;char*c=&hi[hi_new].n[G.cur];if(pad&(K_UP|K_DOWN)){if(++rep>10){rep=8;k|=pad&(K_UP|K_DOWN);}}else rep=0;
    if(k&K_UP){*c=*c=='Z'?' ':*c==' '?'A':*c+1;move();G.ticks=0;}if(k&K_DOWN){*c=*c=='A'?' ':*c==' '?'Z':*c-1;move();G.ticks=0;}
    if(k&(K_A|K_LEFT)){if(G.cur)G.cur--;}else if(k&(YES|K_RIGHT)){beep(6,6);if(G.cur<2)G.cur++;else if(!(k&K_RIGHT)){hi_dirty=1;to(S_TABLE);}}}break;
  }}
/* ---- picture */
const u8*game_palette(int st){return stage_pal[st][0];}
static const u8 paints[3][4][3]={{{70,250,214},{20,218,178},{10,160,136},{6,112,100}},{{250,120,236},{206,66,206},{146,38,156},{98,22,112}},{{214,255,96},{160,222,44},{110,164,24},{72,114,14}}};
const u8*car_paint(int c){return paints[c][0];}
/* route map: plate centres in the scene's metres, Q8 */
static const s16 mx[7]={-3123,-1075,-1075,1075,1075,3123,3123},mz[7]={0,1178,-1178,1178,-1178,1178,-1178};
static int bearing(int dx,int dz){int a,b=0,best=-(1<<30);for(a=0;a<1024;a+=16){int d=(dx*sintab[a]>>8)+(dz*sintab[(a+256)&1023]>>8);if(d>best){best=d;b=a;}}return b;}
static void map_view(void){int i,j,q,n[5],l=G.leg+1,ax,az,bx,bz;n[0]=0;for(i=0;i<l;i++)n[i+1]=(i<<1)+1+G.route[i];n[l]=G.next;
  scene_begin(8,0,113,(sintab[(G.ticks*3)&1023]*160)>>14,4650,-4000,0,-140);for(i=0;i<MESH_MAPN;i++)scene_mesh(MESH_MAP+i,0,0,0,0,0,0);
  q=G.ticks<12?0:G.ticks>52?256:(G.ticks-12)*32/5;
  for(i=0;i<l;i++){ax=mx[n[i]];az=mz[n[i]];bx=mx[n[i+1]];bz=mz[n[i+1]];for(j=1;j<8;j++){if(i==l-1&&q<j*32)break;scene_disc(ax+(bx-ax)*j/8,250,az+(bz-az)*j/8,64,C_YEL);}}
  ax=mx[n[l-1]];az=mz[n[l-1]];bx=mx[n[l]];bz=mz[n[l]];mesh_half=1;scene_mesh(MESH_HERO+G.car,ax+((bx-ax)*q>>8),260,az+((bz-az)*q>>8),bearing(bx-ax,bz-az),0,0);mesh_half=0;}
/* the endings: the car drives off under the aurora, or among rising paper lanterns */
static void end_view(void){int w=G.stage==6,t=G.state==S_END?G.ticks:271,i,done=0,z,m=w?MESH_ENDB:MESH_ENDA,n=w?MESH_ENDBN:MESH_ENDAN;const Prop*p=w?props_b:props_a;if(t>270)t=270;
  z=-2300+t*(w?64:28);if(!w&&z>5000)z=5000;
  scene_begin(w?10:9,w?6:5,w?106:112,w?500-t*2:-900+t*3,w?1250+t:1200+t,-4700+t*4,w?1012:1016-t/16,0);dl.panx=(w?60:380)+t/6;
  for(i=0;i<n;i++)scene_mesh(m+i,0,0,0,0,0,0);
  if(w)for(i=0;i<16;i++){int a=(i*97&63)-32,x=(a<0?a*190-1700:a*190+1700),y=((i*2113+(int)G.ticks*(18+(i&3)*5))%9000)-700,d=2600+(i*1231)%11000;scene_disc(x+(sintab[(G.ticks*4+i*90)&1023]>>7),y,d,150,C_ORANGE);scene_disc(x+(sintab[(G.ticks*4+i*90)&1023]>>7),y-30,d-20,80,C_YEL);}
  for(;p->mesh;p++){if(!done&&p->z<z){done=1;scene_mesh(MESH_HERO+G.car,w?300:0,0,z,0,z>4000?1:0,0);}scene_mesh(p->mesh,p->x,0,p->z,p->yaw,(p->z+4700)>10000?1:0,0);}
  if(!done)scene_mesh(MESH_HERO+G.car,w?300:0,0,z,0,0,0);}
static const u8 tints[5]={RC_NONE,RC_RED,RC_BLUE,RC_WHITE,RC_ORANGE};
void game_view(void){static Car c[TN];Car h;const Stage*S=&stages[G.stage];int i,race=G.state==S_RACE||G.state==S_RESULT||G.state==S_TIMES;int M=S->total-1,b=G.clip?G.clip-1:-1;
  h.recol=0;h.hop=0;h.on=1;
  if(G.state==S_MAP){map_view();return;}
  if(G.state==S_END||(G.state==S_RESULT&&G.finished)||(G.state==S_ENTRY&&G.finished)){end_view();return;}
  if(!race){int st=G.state==S_MODE&&G.mode==M_TIME?G.course:0,show=G.state==S_CARS,t=(int)(G.state==S_TITLE||G.state==S_MODE?G.ticks:0)*40+30*256;
    if(t>400*256)t=30*256+t%(370*256);
    if(show){t=196*256;h.idx=t+1000;h.yaw=(G.ticks*6+80)&1023;}else{h.idx=t+1100;h.yaw=(sintab[(G.ticks*4)&1023]*150)>>14;}
    h.u=0;h.branch=0;h.mesh=MESH_HERO+G.car;hor_bias=show?-44:0;view_course(st,-1,t,0,0,c,0,&h,show?600:640);hor_bias=0;return;}
  {int idx=(G.clip?M+G.pos:G.pos)*256+G.posf,u=G.carx*5/8;
    for(i=0;i<G.cars;i++){Tr*t=&G.tr[i];Car*k=&c[i];k->idx=idx+t->d*10/11;k->u=t->x*5/8;k->yaw=0;k->on=t->d>=200&&t->d<30000?t->d<1344?2:1:0;k->mesh=MESH_TRAFFIC+t->kind;k->recol=t->kind==5?0:tints[t->col];k->hop=0;k->branch=G.clip?G.clip-1:t->x>=0;if(!S->fork&&(k->idx>>8)>=M)k->on=0;
      if(t->kind==5){int d=(G.rlane-t->x)/8;k->yaw=d>24?24:d<-24?-24:d;}}
    h.idx=idx+1222;h.u=u;h.branch=G.clip?G.clip-1:G.carx>0;h.yaw=((G.pose-64)*75)>>6;h.mesh=MESH_HERO+G.car;h.recol=G.brake?RC_BRAKE:0;h.hop=G.offroad&&G.speed>4000?(G.ticks&2)*8:0;
    if(!S->fork||G.clip||(h.idx>>8)<M)h.branch=G.clip?G.clip-1:0;
    {int eye=880;if(G.shake)eye+=(G.ticks&1)?20:-20;
     {const int on=(!G.clip&&(h.idx>>8)>=M);if(!S->fork)b=-1;view_course(G.stage,b,idx,u*3/4,(G.pose-64)/10,c,G.cars,0,eye);
      if(on)h.branch=G.carx>0;
      draw_player(G.stage,&h);for(i=0;i<G.cars;i++)if(c[i].on==2)draw_player(G.stage,&c[i]);}
     if((G.drift||(G.offroad&&G.speed>8192)))for(i=0;i<6;i++){int a=(G.ticks*3+i*5)%15;puff(G.stage,h.branch,h.idx-200-a*20,u+(i&1?200:-200)-(G.pose-64)*2,20+a*7,12+a*4,G.offroad?ground_col(a>7?7:6,a>7?1:0):a>7?C_SMOKE2:C_SMOKE);}
     if(G.boost&&!G.offroad)for(i=0;i<2;i++){int r=18+(G.ticks+i)%3*9;puff(G.stage,h.branch,h.idx-215,u+(i?115:-115)-(G.pose-64)*2,75,r,C_ORANGE);puff(G.stage,h.branch,h.idx-220,u+(i?115:-115)-(G.pose-64)*2,75,r/2,C_YEL);}
  }}}
static char nb[8];static const char*num(u32 v,int w){nb[w]=0;while(w--){nb[w]='0'+v%10;v/=10;}return nb;}
#define T_(x,y,s,z,c) gtext(fb,p,x,y,s,z,c)
#define C_(y,s,z,c) gctext(fb,p,y,s,z,c)
/* the HUD draws from a snapshot, so the next tick can already be running */
static const Game*hg;static const char*clock_(u32 t){static char b[8];u32 s=t/60,c=(t%60)*5/3;if(t>=0xFFFF)return "--.--";b[0]='0'+s/100%10;b[1]='0'+s/10%10;b[2]='0'+s%10;b[3]='.';b[4]='0'+c/10;b[5]='0'+c%10;b[6]=0;return s>99?b:b+1;}
static int len(const char*s){int n=0;while(s[n])n++;return n;}
static const char*const lv_name[3]={"EASY","NORMAL","HARD"},*const md_name[3]={"GRAND TOUR","RIVAL DUEL","TIME ATTACK"},*const c_name[3]={"TERN","SKUA","PLOVER"},*const c_info[3]={"BALANCED","FAST BUT HEAVY","QUICK AND NIMBLE"},*const st_name[3]={"TOP SPEED","PICKUP","GRIP"};
static const u8 c_st[3][3]={{4,3,3},{5,2,2},{3,5,5}};
#define G (*hg)
static void table(u8*fb,int p){int i,j;char s[4];gdim(fb,p,24,58,272,136);C_(66,"BEST TIDELINERS",2,2);T_(56,88,"NAME   SCORE   SECS  ROUTE LEVEL",1,4);
  for(i=0;i<8;i++){int y=100+i*11,c=i==hi_new?2:1,r=hi[i].route;s[3]=0;T_(40,y,num(i+1,1),1,c);for(j=0;j<3;j++)s[j]=hi[i].n[j];T_(56,y,s,1,c);T_(98,y,num(hi[i].score,5),1,c);T_(146,y,num(hi[i].secs,3),1,c);for(j=0;j<3;j++)s[j]=j<(r>>4&3)?((r>>j)&1?'R':'L'):'-';T_(188,y,s,1,c);T_(218,y,lv_name[r>>6==2?2:r>>6?0:1],1,c);}}
static void line(u8*fb,int p,int y,const char*n,const char*v,int c){T_(56,y+4,n,1,4);T_(264-len(v)*12,y,v,2,c);}
static void arrows(u8*fb,int p,int x0,int x1,int y){int i,o=(G.ticks>>3)&1;for(i=0;i<5;i++){grect(fb,p,x0-o+i*2,y+4-i,2,1+i*2,C_YEL);grect(fb,p,x1+o-i*2,y+4-i,2,1+i*2,C_YEL);}}
static void flakes(u8*fb,int p,int v,int sh){int i;for(i=0;i<36;i++){int z=1+(i&3),a=(i*73+(int)G.ticks*z*(1+(v>>6))/2)%224,b=((i*151+(int)G.ticks*z/2-sh*z)&511)*5/8;if(b>=0&&b<318)grect(fb,p,b,a<222?a:221,z>2?2:1,z>2?2:1,1);}}
static const char*const n3[4]={"","1","2","3"};
void game_hud(const Game*state_,u8*fb,int p){int i;const Stage*S;hg=state_;S=&stages[G.stage];
  switch(G.state){
  case S_TITLE:glogo(fb,p,14,14,"TIDELINE",6,2,C_DRED);glogo(fb,p,232,60,"GT",6,3,C_DRED);if(G.ticks&16)C_(190,"PRESS START",2,1);C_(212,"B START   A RECORDS",1,4);break;
  case S_MODE:{gdim(fb,p,44,18,232,122);C_(26,"CHOOSE YOUR RACE",1,4);for(i=0;i<3;i++){int m=i==G.mode;T_(94,42+i*20,md_name[i],2,m?2:1);if(m)grect(fb,p,76+((G.ticks>>3)&1),44+i*20,9,9,3);}
    if(G.mode==M_TIME){C_(108,stages[G.course].name,1,2);T_(106,124,"BEST",1,4);T_(142,122,clock_(ta[G.course]),2,1);}else{C_(106,lv_name[G.level],2,2);C_(126,G.mode?"BEAT MARLOW TO THE FINISH":"FOUR COURSES - THREE FORKS",1,1);}
    arrows(fb,p,56,262,108);C_(212,"LEFT/RIGHT CHANGE   B NEXT   A BACK",1,1);}break;
  case S_CARS:{C_(12,"CHOOSE YOUR CAR",1,1);C_(26,c_name[G.car],4,2);arrows(fb,p,30,288,34);gdim(fb,p,64,160,192,46);C_(163,c_info[G.car],1,1);
    for(i=0;i<3;i++){int j;T_(76,174+i*10,st_name[i],1,4);for(j=0;j<5;j++)grect(fb,p,150+j*19,174+i*10,17,7,j<c_st[G.car][i]?(i==0?3:i==1?2:4):C_BLACK);}C_(212,"B NEXT   A BACK",1,1);}break;
  case S_MUSIC:gdim(fb,p,60,58,200,136);C_(68,"CHOOSE YOUR MUSIC",1,2);for(i=0;i<5;i++)T_(82,(i==G.track?88:92)+i*20,trk_name[i],i==G.track?2:1,i==G.track?2:1);grect(fb,p,68+((G.ticks>>3)&1),91+G.track*20,8,8,3);break;
  case S_TABLE:table(fb,p);break;
  case S_MAP:{static const char*const l[3]={"LEG 2 OF 4","LEG 3 OF 4","LEG 4 OF 4"};gdim(fb,p,88,8,144,22);C_(12,l[G.leg],2,2);i=len(stages[G.next].name)*12+16;gdim(fb,p,160-i/2,190,i,22);C_(194,stages[G.next].name,2,1);}break;
  case S_END:if(G.stage==5)flakes(fb,p,0,0);if(G.ticks>30){const char*t=G.stage==6?"THE LAMPS RISE FOR YOU":"ABOVE THE CLOUDS AT LAST";C_(18,t,2,1);}break;
  case S_ENTRY:{char s[2];s[1]=0;gdim(fb,p,40,58,240,130);C_(66,"NEW RECORD!",2,2);T_(112,84,"RANK",1,4);T_(142,84,num(hi_new+1,1),1,1);C_(96,"ENTER YOUR INITIALS",1,1);for(i=0;i<3;i++){s[0]=hi[hi_new].n[i];if(i!=G.cur||(G.ticks&15)<11)T_(100+i*44,112,s,5,i==G.cur?2:1);}C_(166,"UP/DOWN LETTER   B NEXT   A BACK",1,4);}break;
  case S_RACE:{int v=G.speed>>8,n;const char*t;
    if(G.gm==M_TIME){T_(8,6,"TIME",1,2);T_(8,16,clock_(G.total_t),2,1);T_(224,6,"BEST",1,2);T_(256,6,clock_(ta[G.stage]),1,1);}
    else{T_(8,6,"TIME",1,2);T_(8,16,num(G.timer,2),3,G.timer<10&&(G.ticks&8)?3:1);T_(224,6,"SCORE",1,2);T_(260,6,num(G.score,5),1,1);
      T_(224,18,"STAGE",1,2);T_(260,18,num(G.leg+1,1),1,1);T_(266,18,"/4",1,1);}
    if(G.combo>1){char x[3]="X2";x[1]='0'+G.combo;T_(50,16,x,3,G.combo_t<30&&(G.ticks&4)?C_ORANGE:2);grect(fb,p,50,40,G.combo_t*36/120,2,C_ORANGE);}
    if(G.gm==M_DUEL){int g=G.finished?G.fgap:(G.rgap-1600)>>7,m=g<0?-g:g;if(m>999)m=999;T_(8,44,g>0?"2ND":"1ST",2,g>0?1:2);T_(8,62,"GAP",1,4);T_(30,62,num(m,3),1,1);T_(49,62,"M",1,1);}
    t=S->name;if(G.race_ticks<100||G.fade||(G.pos<60&&!G.clip))C_(40,t,2,1);
    /* course progress + route tree */
    grect(fb,p,72,10,140,3,C_BLACK);{int L=S->n+S->branch,q=(G.clip?S->n+G.pos:G.pos)*140/L;grect(fb,p,72,10,q>140?140:q,3,4);if(S->fork)grect(fb,p,72+S->n*140/L,7,2,9,2);
      if(G.gm==M_DUEL){int r=q+(G.rgap-1600)*140/(282*L);if(r<0)r=0;if(r>139)r=139;grect(fb,p,72+r-1,8,3,7,C_PINK);}grect(fb,p,72+q-1,8,3,7,3);}
    if(G.gm!=M_TIME)for(i=0;i<=G.leg&&i<4;i++){int y=30+i*7,o=0,j;for(j=0;j<i;j++)o+=G.route[j]?6:-6;grect(fb,p,284+o,y,5,5,i==G.leg?3:1);}
    /* speed: number and rev bar */
    T_(222,196,num(v+(v>>3),3),3,G.boost?2:1);T_(282,210,"KPH",1,2);{int g=v<50?v*36/50:v<95?(v-50)*36/45:v<145?(v-95)*36/50:v<195?(v-145)*36/50:(v-195)*36/60;int gear=v<50?1:v<95?2:v<145?3:v<195?4:5;for(i=0;i<18;i++)grect(fb,p,222+i*4,188-(i>>2),3,4+(i>>2),i*2<=g&&v?(i>14?3:i>10?2:4):C_BLACK);T_(300,186,num(gear,1),2,1);}
    if(G.stage==5)flakes(fb,p,v,G.carx/40);
    if(G.count){C_(92,n3[(G.count+19)/20],6,2);C_(62,trk_name[G.track],1,4);}
    if(G.msg_t){n=len(G.msg);C_(60,G.msg,n<9?3:2,2);}
    if(G.demo&&(G.ticks&16))C_(206,"DEMO - PRESS START",1,1);
    if(G.paused){gdim(fb,p,92,88,136,50);C_(96,"PAUSED",3,1);C_(124,"START RESUMES   A QUITS",1,4);}
    if(!G.clip&&S->fork&&G.gm!=M_TIME&&G.pos+110>S->n&&(G.ticks&8)){int y=G.msg_t?82:66;const char*r=stages[G.leg*2+2].name;T_(40,y,"LEFT",2,2);T_(236,y,"RIGHT",2,2);T_(16,y+18,stages[G.leg*2+1].name,1,1);T_(308-len(r)*6,y+18,r,1,1);}
    if(G.fade)for(i=0;i<G.fade*9;i++){grect(fb,p,0,i,320,1,C_BLACK);grect(fb,p,0,223-i,320,1,C_BLACK);}
    }break;
  case S_TIMES:gdim(fb,p,40,50,240,122);C_(58,"TIME ATTACK",2,2);C_(80,S->name,1,1);T_(76,100,"TIME",2,4);T_(150,100,clock_(G.total_t),2,1);T_(76,122,"BEST",2,4);T_(150,122,clock_(ta[G.stage]),2,1);if(G.newbest&&(G.ticks&8))C_(142,"NEW BEST TIME!",2,2);if(G.ticks&16)C_(160,"PRESS START",1,1);break;
  case S_RESULT:if(G.finished&&G.stage==5)flakes(fb,p,0,0);gdim(fb,p,40,18,240,186);C_(26,G.finished?(G.stage==5?"AURORA PASS CONQUERED":"CAUSEWAY CONQUERED"):"OUT OF TIME",G.stage==5&&G.finished?1:2,2);if(!G.finished)C_(46,"TRY AGAIN",1,1);
    {char q[8];const char*x;int k;for(k=0;k<8;k++){static const char*const l[8]={"SCORE","DRIVE TIME","OVERTAKES","CLOSE CALLS","BUMPS","BEST CHAIN","LEVEL","MARLOW"};x=q;
      switch(k){case 0:x=num(G.score,5);break;case 1:x=clock_(G.total_t);break;case 2:x=num(G.overs+G.close_calls,3);break;case 3:x=num(G.close_calls,3);break;case 4:x=num(G.hits,3);break;case 5:x=num(G.best_combo,1);break;case 6:x=lv_name[G.gl];break;case 7:x=G.finished?(G.rwin?"BEATEN":"WON"):"-";break;}
      if(k==7&&G.gm!=M_DUEL)continue;line(fb,p,(G.gm==M_DUEL?52:56)+k*(G.gm==M_DUEL?16:18),l[k],x,1);}}if(G.ticks&16)C_(190,"PRESS START",1,1);break;}}
